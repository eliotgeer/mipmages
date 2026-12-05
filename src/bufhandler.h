#ifndef BUFHANDLER_H
#define BUFHANDLER_H

#include <string>
#include <unordered_map>
#include <vector>
#include "utils/scenedata.h"
#include "utils/shapes/Cone.h"
#include "utils/shapes/Cube.h"
#include "utils/shapes/Cylinder.h"
#include "utils/shapes/Quad.h"
#include "utils/shapes/Sphere.h"
#include <GL/glew.h>
class BufHandler
{
public:
    BufHandler();
    Cube *m_cube;
    Sphere *m_sphere;
    Cylinder *m_cylinder;
    Cone *m_cone;
    Quad *m_quad;

    //called during initialization and when tesselation changes
    void updateVBOCache(std::unordered_map<std::string, std::vector<GLfloat>> &cache, int p1, int p2);

    // helper for converting between enums/filenames and string keys
    std::string getMeshName(ScenePrimitive &primitive);
};

#endif // BUFHANDLER_H
