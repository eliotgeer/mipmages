#ifndef SHAPE_H
#define SHAPE_H

#include <glm/glm.hpp>
#include <vector>

struct VertexPoint {
    glm::vec3 point;
    glm::vec3 normal;
    glm::vec2 uv;
    glm::vec3 tangent;
    glm::vec3 bitangent;
};

class Shape
{
public:
    Shape();
protected:

    static void calculateTriTangents(std::vector<float> &data, VertexPoint *p1, VertexPoint *p2, VertexPoint *p3);
    static void insertVertexPoint(std::vector<float> &data, VertexPoint vertexPoint);
    static void insertVec3(std::vector<float> &data, glm::vec3 v);
    static void insertVec2(std::vector<float> &data, glm::vec2 v);
};

#endif // SHAPE_H
