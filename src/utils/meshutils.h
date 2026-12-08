#ifndef MESHUTILS_H
#define MESHUTILS_H

#include "glm/ext/vector_float2.hpp"
#include "glm/ext/vector_float3.hpp"
#include <vector>
class MeshUtils
{
public:
    MeshUtils();
    static bool loadOBJ(const char *path,
                            std::vector<glm::vec3> &out_vertices,
                            std::vector<glm::vec2> &out_uvs,
                            std::vector<glm::vec3> &out_normals,
                            std::vector<glm::vec3> &out_tangents,
                            std::vector<glm::vec3> &out_bitangents);
};

#endif // MESHUTILS_H
