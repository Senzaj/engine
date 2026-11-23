#version 330 core
in vec3 position, normal;
in vec2 colorUV, normalUV, metallicUV, roughnessUV, opacityUV;
in vec4 tangent;
out vec4 FragColor;

uniform vec3 lightPos, cameraPos, lightColor;
uniform float brightness;
uniform float ambientIntensity;
uniform vec4 baseColor;
uniform float metallicFactor, roughnessFactor, normalScale, normalUvSign, alphaCutoff;
// Коды режима альфа: 0 — непрозрачный, 1 — маска, 2 — смешивание.
uniform int alphaMode;
uniform bool packedMetallicRoughness;
uniform sampler2D colorMap, normalMap, metallicMap, roughnessMap, opacityMap;
uniform bool hasColorMap, hasNormalMap, hasMetallicMap, hasRoughnessMap, hasOpacityMap;

// Переводит нормаль из карты в координаты сцены.
vec3 surfaceNormal()
{
    vec3 n = normalize(normal);
    if (!hasNormalMap) return n;

    vec3 t = tangent.xyz;
    float handedness = tangent.w;
    if (dot(t, t) < 0.000001) {
        // Без касательных восстанавливаем направления U и V по производным.
        vec2 uvX = dFdx(normalUV), uvY = dFdy(normalUV);
        float determinant = uvX.x * uvY.y - uvX.y * uvY.x;
        if (abs(determinant) < 1e-12) return n;
        vec3 dx = dFdx(position), dy = dFdy(position);
        t = (dx * uvY.y - dy * uvX.y) / determinant;
        vec3 alongV = (dy * uvX.x - dx * uvY.x) / determinant;
        handedness = sign(dot(cross(n, t), alongV)) * normalUvSign;
    }
    t -= n * dot(n, t);
    if (dot(t, t) < 1e-12) return n;
    t = normalize(t);
    vec3 b = cross(n, t) * handedness;
    vec3 sampled = texture(normalMap, normalUV).xyz * 2.0 - 1.0;
    sampled.xy *= normalScale;
    return normalize(t * sampled.x + b * sampled.y + n * sampled.z);
}

// Модель GGX рассчитывает рассеянный свет и блик с учётом материала.
vec3 pointLighting(vec3 albedo, vec3 n, float metallic, float roughness)
{
    vec3 toLight = lightPos - position;
    vec3 l = normalize(toLight);
    vec3 v = normalize(cameraPos - position);
    vec3 h = normalize(v + l);
    float nl = max(dot(n, l), 0.0);
    float nv = max(dot(n, v), 0.001);
    float nh = clamp(dot(n, h), 0.0, 1.0);
    float vh = clamp(dot(v, h), 0.0, 1.0);

    float a = roughness * roughness;
    float a2 = a * a;
    float d = (1.0 - nh * nh) + nh * nh * a2;
    float distribution = a2 / (3.141593 * d * d);
    float visibility = 0.5 / max(nl * sqrt(nv * nv * (1.0 - a2) + a2)
                                + nv * sqrt(nl * nl * (1.0 - a2) + a2), 0.00001);
    vec3 f0 = mix(vec3(0.04), albedo, metallic);
    vec3 fresnel = f0 + (1.0 - f0) * pow(1.0 - vh, 5.0);
    vec3 specular = distribution * visibility * fresnel;
    vec3 diffuse = (1.0 - fresnel) * (1.0 - metallic) * albedo / 3.141593;
    float intensity = brightness / (1.0 + 0.18 * dot(toLight, toLight));
    return albedo * ambientIntensity + (diffuse + specular) * lightColor * intensity * nl;
}

// Применяет карты материала, освещение и прозрачность.
void main()
{
    vec4 color = baseColor;
    if (hasColorMap) {
        vec4 sampleColor = texture(colorMap, colorUV);
        // Переводим цвет из sRGB в линейное пространство перед расчётом света.
        color.rgb *= pow(sampleColor.rgb, vec3(2.2));
        color.a *= sampleColor.a;
    }
    if (hasOpacityMap) color.a *= texture(opacityMap, opacityUV).r;
    vec3 n = surfaceNormal();
    if (alphaMode == 1 && color.a < alphaCutoff) discard;
    if (!gl_FrontFacing) n = -n;

    float metallic = metallicFactor;
    float roughness = roughnessFactor;
    if (hasMetallicMap) {
        vec4 value = texture(metallicMap, metallicUV);
        metallic *= packedMetallicRoughness ? value.b : value.r;
    }
    if (hasRoughnessMap) {
        vec4 value = texture(roughnessMap, roughnessUV);
        roughness *= packedMetallicRoughness ? value.g : value.r;
    }
    vec3 lit = pointLighting(color.rgb, n, clamp(metallic, 0.0, 1.0), clamp(roughness, 0.05, 1.0));
    // Сжимаем яркость бликов и переводим цвет для вывода на экран.
    vec3 displayColor = pow(lit / (1.0 + lit), vec3(1.0 / 2.2));
    FragColor = vec4(displayColor, alphaMode == 2 ? color.a : 1.0);
}
