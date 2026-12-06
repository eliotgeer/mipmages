#include "linearskinning.h"
#include <fstream>
#include <iostream>

// ------------------- loading a rigged character from a .skin file (this was made with help from ai)

// the file is plain text and looks like this:
//   skin 2
//   joints N
//   index parent x y z name (one line per joint, parents always before children)
//   parts P
//   firstVertex vertexCount r g b texture      (one line per part, my wizard has one part)
//   vertices M
//   px py pz nx ny nz u v w0 w1 w2 w3 j0 j1 j2 j3      (one line per vertex, every 3 are a triangle)
bool linearskinning::loadFromFile(const std::string &path, linearskinning &mesh, Skeleton &skeleton) {
    std::ifstream file(path);

    // first line is "skin 2"
    std::string word;
    int version = 0;
    file >> word >> version;

    // ---- joints
    int jointCount = 0;
    file >> word >> jointCount;

    std::vector<glm::vec3> jointPositions; // where every joint is in the scene, in the rest pose

    for (int i = 0; i < jointCount; i++) {
        int index = 0;
        int parent = 0;
        glm::vec3 position;
        std::string name;
        file >> index >> parent >> position.x >> position.y >> position.z;
        std::getline(file, name); // the name is the rest of the line

        // the file says where the joint is in the scene, my skeleton wants it measured from its parent
        glm::vec3 offset = position;
        if (parent >= 0) {
            offset = position - jointPositions[parent];
        }

        skeleton.addJoint(name, parent, offset);
        jointPositions.push_back(position);
    }
    skeleton.updateWorldMatrices();

    // ---- texture
    // the file lists which stretch of the vertices uses which image, one line per part
    // my wizard has one image for all of him, so i only take the image of the first line
    // this is the one check i keep: it catches a file that is not there and my old .skin files (they have no parts)
    int partCount = 0;
    file >> word >> partCount;
    if (!file || word != "parts") {
        std::cerr << "could not read " << path << " (an old file? export it again with export_skin.py)" << std::endl;
        return false;
    }

    // first vertex, vertex count and flat color come before the image name
    // i read them so the line lines up, but with one image i dont use them
    int firstVertex, partVertexCount;
    glm::vec3 color;
    std::string texture;
    file >> firstVertex >> partVertexCount >> color.x >> color.y >> color.z >> texture;

    // the image is written next to the .skin file, so it is in the same folder
    mesh.texture = path.substr(0, path.find_last_of("/\\") + 1) + texture;

    // skip to the end of the parts lines
    std::string line;
    for (int i = 0; i < partCount; i++) std::getline(file, line);

    // ---- vertices
    int vertexCount = 0;
    file >> word >> vertexCount;
    mesh.vertices.reserve(vertexCount);

    for (int i = 0; i < vertexCount; i++) {
        SkinVertex v;
        file >> v.position.x >> v.position.y >> v.position.z
            >> v.normal.x >> v.normal.y >> v.normal.z
            >> v.uv.x >> v.uv.y
            >> v.weights.x >> v.weights.y >> v.weights.z >> v.weights.w
            >> v.joints.x >> v.joints.y >> v.joints.z >> v.joints.w;
        mesh.vertices.push_back(v);
    }

    std::cout << "loaded " << path << ": " << jointCount << " joints, "
              << vertexCount << " vertices" << std::endl;
    return true;
}