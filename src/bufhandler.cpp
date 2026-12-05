#include "bufhandler.h"
#include "utils/shapes/Cube.h"
#include "utils/shapes/Quad.h"


BufHandler::BufHandler() {
    m_cube = new Cube();
    m_sphere = new Sphere();
    m_cylinder = new Cylinder();
    m_cone = new Cone();
    m_quad = new Quad();
}

void BufHandler::updateVBOCache(std::unordered_map<std::string, std::vector<GLfloat>> &cache, int p1, int p2){
    m_cube->updateParams(p1);
    cache["cube"] = m_cube->generateShape();

    m_sphere->updateParams(p1, p2);
    cache["sphere"] = m_sphere->generateShape();

    m_cylinder->updateParams(p1, p2);
    cache["cylinder"] = m_cylinder->generateShape();

    m_cone->updateParams(p1, p2);
    cache["cone"] = m_cone->generateShape();

    // this call is unnessecary because the quad stays the same
    cache["quad"] = m_quad->generateShape();
}

std::string BufHandler::getMeshName(ScenePrimitive &primitive){
    switch (primitive.type) {
    case PrimitiveType::PRIMITIVE_CUBE: {return "cube";}
    case PrimitiveType::PRIMITIVE_CONE: {return "cone";}
    case PrimitiveType::PRIMITIVE_CYLINDER: {return "cylinder";}
    case PrimitiveType::PRIMITIVE_SPHERE: {return "sphere";}
    case PrimitiveType::PRIMITIVE_QUAD: {return "quad";}
    case PrimitiveType::PRIMITIVE_MESH: {return primitive.meshfile;}
    break;
    }
}
