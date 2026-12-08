#include "Quad.h"
#include "glm/ext/quaternion_geometric.hpp"

void Quad::makeTile(glm::vec3 topLeft,
                    glm::vec3 topRight,
                    glm::vec3 bottomLeft,
                    glm::vec3 bottomRight,
                    float u0, float u1, float v0, float v1) {

    // normal will be the same for each point, but it has to point outward
    glm::vec3 edge1 = bottomLeft - topLeft;
    glm::vec3 edge2 = topRight - topLeft;
    glm::vec3 normal = glm::normalize(glm::cross(edge1, edge2));

    // Quad::insertVec3(this->m_vertexData, topLeft);
    // Quad::insertVec3(this->m_vertexData, normal);
    // Quad::insertVec2(this->m_vertexData, glm::vec2(u0, v0));
    VertexPoint p1 = VertexPoint{
        topLeft,
        normal,
        glm::vec2(u0, v0)
    };
    // Quad::insertVec3(this->m_vertexData, bottomLeft);
    // Quad::insertVec3(this->m_vertexData, normal);
    // Quad::insertVec2(this->m_vertexData, glm::vec2(u0, v1));
    VertexPoint p2 = VertexPoint{
        bottomLeft,
        normal,
        glm::vec2(u0, v1)
    };
    // Quad::insertVec3(this->m_vertexData, bottomRight);
    // Quad::insertVec3(this->m_vertexData, normal);
    // Quad::insertVec2(this->m_vertexData, glm::vec2(u1, v1));
    VertexPoint p3 = VertexPoint{
        bottomRight,
        normal,
        glm::vec2(u1, v1)
    };
    // Quad::insertVec3(this->m_vertexData, topLeft);
    // Quad::insertVec3(this->m_vertexData, normal);
    // Quad::insertVec2(this->m_vertexData, glm::vec2(u0, v0));
    VertexPoint p4 = VertexPoint{
        topLeft,
        normal,
        glm::vec2(u0, v0)
    };
    // Quad::insertVec3(this->m_vertexData, bottomRight);
    // Quad::insertVec3(this->m_vertexData, normal);
    // Quad::insertVec2(this->m_vertexData, glm::vec2(u1, v1));
    VertexPoint p5 = VertexPoint{
        bottomRight,
        normal,
        glm::vec2(u1, v1)
    };
    // Quad::insertVec3(this->m_vertexData, topRight);
    // Quad::insertVec3(this->m_vertexData, normal);
    // Quad::insertVec2(this->m_vertexData, glm::vec2(u1, v0));
    VertexPoint p6 = VertexPoint{
        topRight,
        normal,
        glm::vec2(u1, v0)
    };

    calculateTriTangents(this->m_vertexData, &p1, &p2, &p3);
    calculateTriTangents(this->m_vertexData, &p4, &p5, &p6);
}

void Quad::setVertexData() {
    this->m_vertexData.clear();
    makeTile(glm::vec3(-0.5, 0.5, 0), glm::vec3(0.5, 0.5, 0),
            glm::vec3(-0.5, -0.5, 0), glm::vec3(0.5, -0.5, 0),
             0, 1, 1, 0);
}

void Quad::insertVec3(std::vector<float> &data, glm::vec3 v) {
    data.push_back(v.x);
    data.push_back(v.y);
    data.push_back(v.z);
}

void Quad::insertVec2(std::vector<float> &data, glm::vec2 v) {
    data.push_back(v.x);
    data.push_back(v.y);
}
