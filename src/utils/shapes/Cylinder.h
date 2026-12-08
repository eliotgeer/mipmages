#pragma once

#include "utils/shapes/shape.h"
#include <vector>
#include <glm/glm.hpp>

class Cylinder : public Shape
{
public:
    void updateParams(int param1, int param2);
    std::vector<float> generateShape() { return m_vertexData; }

private:
    void insertVec3(std::vector<float> &data, glm::vec3 v);
    void insertVec2(std::vector<float> &data, glm::vec2 v);
    glm::vec2 getCapUV(const glm::vec3 &p, bool isTop) ;
    void setVertexData();
    void makeCapSlice(float currentTheta, float nextTheta, bool isTop);
    void makeSlopeSlice(float currentTheta, float nextTheta);
    void makeWedge(float currentTheta, float nextTheta);
    void makeCapTile(glm::vec3 v1,
                     glm::vec3 v2,
                     glm::vec3 v3,
                     glm::vec3 normal, bool isTop);

    glm::vec3 calcNorm(glm::vec3& pt);
    void makeSlopeTile(glm::vec3 topLeft,
                       glm::vec3 topRight,
                       glm::vec3 bottomLeft,
                       glm::vec3 bottomRight,
                       glm::vec2 uvTL, glm::vec2 uvTR, glm::vec2 uvBL, glm::vec2 uvBR);

    std::vector<float> m_vertexData;
    int m_param1;
    int m_param2;
    float m_radius = 0.5;
};
