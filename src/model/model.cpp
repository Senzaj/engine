#include "model.h"

#include <algorithm>
#include <assimp/Importer.hpp>
#include <assimp/GltfMaterial.h>
#include <assimp/postprocess.h>
#include <stb_image.h>

namespace fs = std::filesystem;

// Приводит UV к верхнему краю изображения как началу отсчёта.
static glm::vec2 textureUV(const aiMesh& mesh, const TextureMap& map, unsigned int index, UvOrigin origin)
{
    if (!map.id) return {};
    const aiVector3D& uv = mesh.mTextureCoords[map.uvChannel][index];
    float v = origin == UvOrigin::BottomLeft ? 1.0f - uv.y : uv.y;
    return {uv.x, v};
}

// Собирает вершины и UV для каждой карты материала.
static std::vector<Vertex> readVertices(const aiMesh& mesh, const Material& material, UvOrigin uvOrigin)
{
    std::vector<Vertex> vertices(mesh.mNumVertices);
    for (unsigned int index = 0; index < mesh.mNumVertices; ++index) {
        const aiVector3D& position = mesh.mVertices[index];
        const aiVector3D& normal = mesh.mNormals[index];
        Vertex& vertex = vertices[index];
        vertex.position = {position.x, position.y, position.z};
        vertex.normal = {normal.x, normal.y, normal.z};
        vertex.colorUV = textureUV(mesh, material.baseColorMap, index, uvOrigin);
        vertex.normalUV = textureUV(mesh, material.normalMap, index, uvOrigin);
        vertex.metallicUV = textureUV(mesh, material.metallicMap, index, uvOrigin);
        vertex.roughnessUV = textureUV(mesh, material.roughnessMap, index, uvOrigin);
        vertex.opacityUV = textureUV(mesh, material.opacityMap, index, uvOrigin);

        if (mesh.HasTangentsAndBitangents() && material.normalMap.uvChannel == 0) {
            const aiVector3D& t = mesh.mTangents[index];
            const aiVector3D& b = mesh.mBitangents[index];
            glm::vec3 tangent(t.x, t.y, t.z);
            // Знак сохраняет направление второй оси на зеркальных участках UV.
            float orientation = glm::dot(glm::cross(vertex.normal, tangent), glm::vec3(b.x, b.y, b.z));
            vertex.tangent = glm::vec4(tangent, orientation < 0 ? -1.f : 1.f);
        }
    }
    return vertices;
}

// Собирает индексы треугольников для OpenGL.
static std::vector<unsigned int> readTriangleIndices(const aiMesh& mesh)
{
    std::vector<unsigned int> indices;
    for (unsigned int index = 0; index < mesh.mNumFaces; ++index) {
        const aiFace& face = mesh.mFaces[index];
        if (face.mNumIndices == 3) {
            indices.push_back(face.mIndices[0]);
            indices.push_back(face.mIndices[1]);
            indices.push_back(face.mIndices[2]);
        }
    }
    return indices;
}

// Импортирует модель, центрирует её и создаёт меши.
Model::Model(const fs::path& path, UvOrigin uvOrigin)
{
    Assimp::Importer importer;
    importer.SetPropertyInteger(AI_CONFIG_PP_SBP_REMOVE, aiPrimitiveType_POINT | aiPrimitiveType_LINE);
    // Отдельные меши нужны для сортировки прозрачных частей.
    importer.SetPropertyBool(AI_CONFIG_PP_PTV_KEEP_HIERARCHY, true);
    importer.SetPropertyBool(AI_CONFIG_PP_PTV_NORMALIZE, true);

    const unsigned int importSteps = aiProcess_Triangulate | aiProcess_SortByPType |
        aiProcess_GenSmoothNormals | aiProcess_TransformUVCoords | aiProcess_PreTransformVertices;
    const aiScene* scene = importer.ReadFile(path.string(), importSteps);
    if (!scene || !scene->HasMeshes()) {
        std::cerr << "Cannot import " << path << ": " << importer.GetErrorString() << '\n';
        return;
    }

    // Белый пиксель заменяет отсутствующие карты в слотах текстур.
    const unsigned char white[] = {255, 255, 255, 255};
    glGenTextures(1, &whiteTexture);
    glBindTexture(GL_TEXTURE_2D, whiteTexture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, white);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);

    for (unsigned int index = 0; index < scene->mNumMeshes; ++index) {
        const aiMesh& mesh = *scene->mMeshes[index];
        if (!mesh.HasFaces() || !mesh.HasNormals()) {
            continue;
        }
        auto indices = readTriangleIndices(mesh);
        if (indices.empty()) {
            continue;
        }

        Material material = readMaterial(*scene, mesh, path.parent_path(), uvOrigin);
        auto vertices = readVertices(mesh, material, uvOrigin);
        meshes.emplace_back(vertices, indices, material);
    }
}

// Читает параметры материала и привязки текстур из Assimp.
Material Model::readMaterial(const aiScene& scene, const aiMesh& mesh, const fs::path& directory,
                             UvOrigin uvOrigin)
{
    const aiMaterial& source = *scene.mMaterials[mesh.mMaterialIndex];
    auto readMap = [&](aiTextureType type) {
        TextureMap map;
        aiString name;
        if (source.GetTexture(type, 0, &name, nullptr, &map.uvChannel) == AI_SUCCESS &&
            mesh.HasTextureCoords(map.uvChannel)) {
            map.id = loadTexture(scene, directory, name.C_Str());
        }
        return map;
    };

    Material material;
    aiColor4D color(1, 1, 1, 1);
    if (source.Get(AI_MATKEY_BASE_COLOR, color) != AI_SUCCESS) {
        source.Get(AI_MATKEY_COLOR_DIFFUSE, color);
    }
    material.color = {color.r, color.g, color.b, color.a};
    material.baseColorMap = readMap(aiTextureType_BASE_COLOR);
    if (!material.baseColorMap.id) material.baseColorMap = readMap(aiTextureType_DIFFUSE);
    material.normalMap = readMap(aiTextureType_NORMALS);
    material.metallicMap = readMap(aiTextureType_METALNESS);
    material.roughnessMap = readMap(aiTextureType_DIFFUSE_ROUGHNESS);
    material.opacityMap = readMap(aiTextureType_OPACITY);
    if (material.metallicMap.id) material.metallic = 1.0f;
    if (material.roughnessMap.id) material.roughness = 1.0f;
    source.Get(AI_MATKEY_METALLIC_FACTOR, material.metallic);
    source.Get(AI_MATKEY_ROUGHNESS_FACTOR, material.roughness);
    source.Get(AI_MATKEY_GLTF_TEXTURE_SCALE(aiTextureType_NORMALS, 0), material.normalScale);

    aiString mode;
    if (source.Get(AI_MATKEY_GLTF_ALPHAMODE, mode) == AI_SUCCESS) {
        // В glTF зелёный канал хранит шероховатость, синий — металличность.
        material.packedMetallicRoughness = true;
        int doubleSided = 0;
        source.Get(AI_MATKEY_TWOSIDED, doubleSided);
        material.doubleSided = doubleSided != 0;
        std::string alphaMode = mode.C_Str();
        if (alphaMode == "MASK") material.alphaMode = AlphaMode::Mask;
        if (alphaMode == "BLEND") material.alphaMode = AlphaMode::Blend;
        source.Get(AI_MATKEY_GLTF_ALPHACUTOFF, material.alphaCutoff);
    } else {
        // Сохраняет направление нормалей при смене направления V.
        if (uvOrigin == UvOrigin::BottomLeft) material.normalUvSign = -1.f;
        source.Get(AI_MATKEY_OPACITY, material.color.a);
        if (material.color.a < 1 || material.opacityMap.id || texturesWithAlpha.contains(material.baseColorMap.id)) {
            material.alphaMode = AlphaMode::Blend;
        }
    }
    return material;
}

// Загружает пиксели в видеопамять и проверяет наличие прозрачности.
static GLuint uploadTexture(int width, int height, GLenum format, const void* pixels, std::set<GLuint>& texturesWithAlpha)
{
    GLuint texture;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, format, GL_UNSIGNED_BYTE, pixels);
    glGenerateMipmap(GL_TEXTURE_2D);
    const auto* bytes = static_cast<const unsigned char*>(pixels);
    const size_t pixelCount = static_cast<size_t>(width) * height;
    for (size_t i = 0; i < pixelCount; ++i) {
        if (bytes[4 * i + 3] < 255) {
            texturesWithAlpha.insert(texture);
            break;
        }
    }
    return texture;
}

// Читает внешнюю текстуру по пути из материала.
static unsigned char* readImageFile(const fs::path& directory, std::string name, int& width, int& height)
{
    std::replace(name.begin(), name.end(), '\\', '/');
    fs::path path = directory / name;
    auto pixels = stbi_load(path.string().c_str(), &width, &height, nullptr, STBI_rgb_alpha);
    if (!pixels && fs::path(name).has_parent_path()) {
        // Если исходный путь недоступен, ищем картинку рядом с моделью.
        path = directory / path.filename();
        pixels = stbi_load(path.string().c_str(), &width, &height, nullptr, STBI_rgb_alpha);
    }
    return pixels;
}

// Загружает встроенную или внешнюю текстуру и сохраняет её в кэше.
GLuint Model::loadTexture(const aiScene& scene, const fs::path& directory, std::string name)
{
    if (textures.contains(name)) {
        return textures.at(name);
    }

    const aiTexture* embedded = scene.GetEmbeddedTexture(name.c_str());
    if (embedded && embedded->mHeight > 0) {
        GLuint texture = uploadTexture(embedded->mWidth, embedded->mHeight, GL_BGRA, embedded->pcData, texturesWithAlpha);
        textures[name] = texture;
        return texture;
    }

    int width, height;
    unsigned char* pixels;
    if (embedded) {
        // У сжатой текстуры mWidth хранит размер в байтах.
        auto bytes = reinterpret_cast<const unsigned char*>(embedded->pcData);
        pixels = stbi_load_from_memory(bytes, embedded->mWidth, &width, &height, nullptr, STBI_rgb_alpha);
    } else {
        pixels = readImageFile(directory, name, width, height);
    }
    if (!pixels) {
        std::cerr << "Cannot load texture " << name << " in " << directory << '\n';
        textures[name] = 0;
        return 0;
    }

    GLuint texture = uploadTexture(width, height, GL_RGBA, pixels, texturesWithAlpha);
    stbi_image_free(pixels);
    textures[name] = texture;
    return texture;
}

Model::~Model()
{
    glDeleteTextures(1, &whiteTexture);
    for (const auto& [name, texture] : textures) {
        glDeleteTextures(1, &texture);
    }
}

// Рисует непрозрачные меши, затем прозрачные от дальних к ближним.
void Model::Draw(Shader& shader, const glm::mat4& view) const
{
    std::vector<const Mesh*> transparent;
    for (const Mesh& mesh : meshes) {
        if (mesh.transparent()) {
            transparent.push_back(&mesh);
        } else {
            mesh.Draw(shader, whiteTexture);
        }
    }
    if (transparent.empty()) return;

    auto depth = [&](const Mesh* mesh) { return (view * glm::vec4(mesh->center(), 1)).z; };
    std::stable_sort(transparent.begin(), transparent.end(), [&](const Mesh* a, const Mesh* b) {
        return depth(a) < depth(b);
    });

    glEnable(GL_BLEND);
    glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
    // Прозрачные части проверяют глубину, но не перекрывают друг друга в буфере глубины.
    glDepthMask(GL_FALSE);
    for (const Mesh* mesh : transparent) mesh->Draw(shader, whiteTexture);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}
