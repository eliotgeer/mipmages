#ifndef LINEARSKINNING_H
#define LINEARSKINNING_H

#include <string>
#include <vector>
#include <glm/glm.hpp>

#include "skeleton.h"

struct SkinVertex {
    glm::vec3 position;  // where the corner is in the bind pose (so t pose or og pose)
    glm::vec3 normal;    // which way the surface faces in the bind pose
    glm::vec2 uv;        // where this corner sits on its texture image, both numbers go from 0 to 1
    glm::vec4 weights;   // how much each of its 4 joints pulls on it, adds up to 1
    glm::ivec4 joints;   // which 4 joints those are (index into the skeleton)
};

class linearskinning
{
public:
    // every 3 vertices make one triangle
    std::vector<SkinVertex> vertices;

    // the image file of the character's texture (one image covers the whole character)
    std::string texture;

    // reads a rigged character from a .skin file (the one my blender script export_skin.py writes)
    // fills the mesh with its vertices and the skeleton with its joints, returns false if the file is bad
    static bool loadFromFile(const std::string &path, linearskinning &mesh, Skeleton &skeleton);
};
#endif // LINEARSKINNING_H