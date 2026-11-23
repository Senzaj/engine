#pragma once

#include <filesystem>
#include <map>
#include <set>
#include <mesh/mesh.h>
#include <assimp/scene.h>

enum class UvOrigin { BottomLeft, TopLeft };

class Model
{
public:
    explicit Model(const std::filesystem::path& path, UvOrigin uvOrigin = UvOrigin::BottomLeft);
    ~Model();
    Model(const Model&) = delete;
    bool loaded() const { return !meshes.empty(); }
    void Draw(Shader& shader, const glm::mat4& view) const;

private:
    std::vector<Mesh> meshes;
    std::map<std::string, GLuint> textures;
    std::set<GLuint> texturesWithAlpha;
    GLuint whiteTexture = 0;
    Material readMaterial(const aiScene& scene, const aiMesh& mesh, const std::filesystem::path& directory,
                          UvOrigin uvOrigin);
    GLuint loadTexture(const aiScene& scene, const std::filesystem::path& directory, std::string name);
};
