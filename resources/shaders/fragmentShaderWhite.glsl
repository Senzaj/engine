#version 330 core
out vec4 FragColor;
uniform vec3 lightColor;
uniform float brightness;

void main()
{
    float glow = 1.0 - exp(-brightness);
    FragColor = vec4(lightColor * glow, 1.0);
}
