#pragma once

#include <shader/shader.h>
#include <vector>

struct TextureMap
{
    GLuint id = 0;
    unsigned int uvChannel = 0;
};

enum class AlphaMode { Opaque, Mask, Blend };

struct Material
{
    glm::vec4 color{1.0f};
    float metallic = 0.0f;
    float roughness = 0.8f;
    float normalScale = 1.0f;
    float alphaCutoff = 0.5f;
    AlphaMode alphaMode = AlphaMode::Opaque;
    bool doubleSided = true;
    bool packedMetallicRoughness = false;
    float normalUvSign = 1.0f;

    TextureMap baseColorMap, normalMap, metallicMap, roughnessMap, opacityMap;
};

struct Vertex
{
    glm::vec3 position{};
    glm::vec3 normal{};
    glm::vec2 colorUV{}, normalUV{}, metallicUV{}, roughnessUV{}, opacityUV{};
    glm::vec4 tangent{}; // XYZ — направление вдоль U, W — ориентация второй оси.
};

class Mesh
{
public:
    Mesh(const std::vector<Vertex>& vertices, const std::vector<unsigned int>& indices,
         const Material& material = {});
    ~Mesh();
    Mesh(const Mesh&) = delete;
    Mesh(Mesh&& other) noexcept;
    void drawGeometry() const;
    void Draw(Shader& shader, GLuint fallback) const;
    bool transparent() const { return material.alphaMode == AlphaMode::Blend; }
    glm::vec3 center() const { return meshCenter; }

private:
    GLuint VAO = 0, VBO = 0, EBO = 0;
    GLsizei indexCount;
    Material material;
    glm::vec3 meshCenter{};
};
