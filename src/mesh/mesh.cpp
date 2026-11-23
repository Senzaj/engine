#include "mesh.h"
#include <utility>

// Загружает геометрию в OpenGL и вычисляет центр меша для сортировки.
Mesh::Mesh(const std::vector<Vertex>& vertices, const std::vector<unsigned int>& indices,
           const Material& material)
    : indexCount(static_cast<GLsizei>(indices.size())), material(material)
{
    glm::vec3 minimum = vertices.front().position;
    glm::vec3 maximum = minimum;
    for (const Vertex& vertex : vertices) {
        minimum = glm::min(minimum, vertex.position);
        maximum = glm::max(maximum, vertex.position);
    }
    meshCenter = (minimum + maximum) * 0.5f;

    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &EBO);

    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);

    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), vertices.data(), GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);

    auto attribute = [](GLuint location, int components, size_t offset) {
        glEnableVertexAttribArray(location);
        glVertexAttribPointer(location, components, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                              reinterpret_cast<const void*>(offset));
    };
    attribute(0, 3, offsetof(Vertex, position));
    attribute(1, 3, offsetof(Vertex, normal));
    attribute(2, 2, offsetof(Vertex, colorUV));
    attribute(3, 2, offsetof(Vertex, normalUV));
    attribute(4, 2, offsetof(Vertex, metallicUV));
    attribute(5, 2, offsetof(Vertex, roughnessUV));
    attribute(6, 2, offsetof(Vertex, opacityUV));
    attribute(7, 4, offsetof(Vertex, tangent));

    glBindVertexArray(0);
}

// Передаёт владение буферами, чтобы они освобождались один раз.
Mesh::Mesh(Mesh&& other) noexcept
    : VAO(std::exchange(other.VAO, 0)), VBO(std::exchange(other.VBO, 0)),
      EBO(std::exchange(other.EBO, 0)), indexCount(other.indexCount),
      material(other.material), meshCenter(other.meshCenter) {}

Mesh::~Mesh()
{
    glDeleteBuffers(1, &EBO);
    glDeleteBuffers(1, &VBO);
    glDeleteVertexArrays(1, &VAO);
}

// Привязывает карту материала к текстурному слоту.
static void bindMap(Shader& shader, const TextureMap& map, GLuint fallback, int unit,
                    const char* samplerName, const char* enabledName)
{
    shader.setInt(samplerName, unit);
    shader.setBool(enabledName, map.id != 0);
    glActiveTexture(GL_TEXTURE0 + unit);
    glBindTexture(GL_TEXTURE_2D, map.id ? map.id : fallback);
}

// Передаёт материал шейдеру и рисует меш.
void Mesh::Draw(Shader& shader, GLuint fallback) const
{
    shader.setVec4("baseColor", material.color);
    shader.setFloat("metallicFactor", material.metallic);
    shader.setFloat("roughnessFactor", material.roughness);
    shader.setFloat("normalScale", material.normalScale);
    shader.setFloat("normalUvSign", material.normalUvSign);
    shader.setFloat("alphaCutoff", material.alphaCutoff);
    shader.setInt("alphaMode", static_cast<int>(material.alphaMode));
    shader.setBool("packedMetallicRoughness", material.packedMetallicRoughness);

    bindMap(shader, material.baseColorMap, fallback, 0, "colorMap", "hasColorMap");
    bindMap(shader, material.normalMap, fallback, 1, "normalMap", "hasNormalMap");
    bindMap(shader, material.metallicMap, fallback, 2, "metallicMap", "hasMetallicMap");
    bindMap(shader, material.roughnessMap, fallback, 3, "roughnessMap", "hasRoughnessMap");
    bindMap(shader, material.opacityMap, fallback, 4, "opacityMap", "hasOpacityMap");
    glActiveTexture(GL_TEXTURE0);

    if (!material.doubleSided) glEnable(GL_CULL_FACE);
    drawGeometry();
    if (!material.doubleSided) glDisable(GL_CULL_FACE);
}

void Mesh::drawGeometry() const
{
    glBindVertexArray(VAO);
    glDrawElements(GL_TRIANGLES, indexCount, GL_UNSIGNED_INT, nullptr);
    glBindVertexArray(0);
}
