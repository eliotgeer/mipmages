#ifndef QUAD_H
#define QUAD_H

#include "glm/ext/vector_float3.hpp"
#include "glm/ext/vector_float2.hpp"
#include "utils/shapes/shape.h"
#include <vector>
class Quad : public Shape
{
public:
    std::vector<float> generateShape() {
        setVertexData(); return m_vertexData; }
private:
    void insertVec3(std::vector<float> &data, glm::vec3 v);
    void insertVec2(std::vector<float> &data, glm::vec2 v);
    void setVertexData();
    void makeTile(glm::vec3 topLeft,
                  glm::vec3 topRight,
                  glm::vec3 bottomLeft,
                  glm::vec3 bottomRight, float u0, float u1, float v0, float v1);

    std::vector<float> m_vertexData;
};

#endif // QUAD_H
