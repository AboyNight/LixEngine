#pragma once

#include "lix/Render/Mesh.hpp"

#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace lix {

// Primitive generators and OBJ loading.
namespace meshgen {

std::vector<Vertex> cube(float size = 1.0f);
std::vector<unsigned int> cubeIndices();

std::vector<Vertex> uvSphere(float radius = 0.5f, int segments = 32, int rings = 16);
std::vector<unsigned int> uvSphereIndices(int segments = 32, int rings = 16);

std::vector<Vertex> plane(float size = 1.0f);                        // XZ plane, up = +Y
std::vector<unsigned int> planeIndices();

std::vector<Vertex> gridPlane(float size = 1.0f, int segments = 64); // XZ subdivided
std::vector<unsigned int> gridPlaneIndices(int segments = 64);

std::vector<Vertex> quad();                                          // XY quad facing +Z
std::vector<unsigned int> quadIndices();

// Loads a Wavefront OBJ (positions/normals/uvs, triangulated). Returns false on failure.
bool loadOBJ(const std::string& path, std::vector<Vertex>& outVertices,
             std::vector<unsigned int>& outIndices);

} // namespace meshgen

// Central mesh registry: named primitives and file models.
class AssetManager {
public:
    static AssetManager& get() {
        static AssetManager s;
        return s;
    }

    // Registers the built-in primitives (cube, sphere, plane, water, quad).
    void registerPrimitives();

    // Loads (once) and registers an OBJ file under the given name.
    std::shared_ptr<Mesh> loadOBJ(const std::string& name, const std::string& path);

    std::shared_ptr<Mesh> get(const std::string& name) const;

    const std::unordered_map<std::string, std::shared_ptr<Mesh>>& all() const { return m_meshes; }

private:
    bool registerMesh(const std::string& name, const std::vector<Vertex>& vertices,
                      const std::vector<unsigned int>& indices);

    std::unordered_map<std::string, std::shared_ptr<Mesh>> m_meshes;
};

// Resolves the engine asset directory (assets/shaders, assets/models...).
// Order: LIX_ASSETS env var, then walking up from the working directory and
// the executable directory looking for an "assets" folder.
std::string findAssetDir();

} // namespace lix
