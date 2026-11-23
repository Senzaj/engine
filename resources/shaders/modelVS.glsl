#version 330 core
layout (location = 0) in vec3 aPosition;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec2 aColorUV;
layout (location = 3) in vec2 aNormalUV;
layout (location = 4) in vec2 aMetallicUV;
layout (location = 5) in vec2 aRoughnessUV;
layout (location = 6) in vec2 aOpacityUV;
layout (location = 7) in vec4 aTangent;

out vec3 position, normal;
out vec2 colorUV, normalUV, metallicUV, roughnessUV, opacityUV;
out vec4 tangent;
uniform mat4 projection, view;

void main()
{
    position = aPosition;
    normal = aNormal;
    tangent = aTangent;
    colorUV = aColorUV;
    normalUV = aNormalUV;
    metallicUV = aMetallicUV;
    roughnessUV = aRoughnessUV;
    opacityUV = aOpacityUV;
    gl_Position = projection * view * vec4(position, 1.0);
}
