#include "Cone.h"
#include "glm/ext/scalar_constants.hpp"
#include <iostream>

void Cone::updateParams(int param1, int param2) {
    m_vertexData = std::vector<float>();
    m_param1 = param1;
    (param2 > 2) ? m_param2 = param2 : m_param2 = 3;
    setVertexData();
}

// Task 8: create function(s) to make tiles which you can call later on
// Note: Consider your makeTile() functions from Sphere and Cube
void Cone::makeCapTile(glm::vec3 v1,
                       glm::vec3 v2,
                       glm::vec3 v3){
    // insertVec3(this->m_vertexData, v1);
    // insertVec3(this->m_vertexData, glm::vec3(0, -1, 0));
    // insertVec2(this->m_vertexData, getConeUV(v1));
    VertexPoint p1 = VertexPoint{
        v1,
        glm::vec3(0, -1, 0),
        getConeUV(v1)
    };

    // insertVec3(this->m_vertexData, v2);
    // insertVec3(this->m_vertexData, glm::vec3(0, -1, 0));
    // insertVec2(this->m_vertexData, getConeUV(v2));
    VertexPoint p2 = VertexPoint{
        v2,
        glm::vec3(0, -1, 0),
        getConeUV(v2)
    };

    // insertVec3(this->m_vertexData, v3);
    // insertVec3(this->m_vertexData, glm::vec3(0, -1, 0));
    // insertVec2(this->m_vertexData, getConeUV(v3));
    VertexPoint p3 = VertexPoint{
        v3,
        glm::vec3(0, -1, 0),
        getConeUV(v3)
    };

    calculateTriTangents(this->m_vertexData, &p1, &p2, &p3);

}

void Cone::makeCapSlice(float currentTheta, float nextTheta){
    // Task 8: create a slice of the cap face using your
    //         make tile function(s)
    // Note: think about how param 1 comes into play here!

    //center at (0, -0.5, 0)
    glm::vec3 center(0, -0.5, 0);

    //currentTheta pos: (x, -0.5, z)
    float x = 0.5f * cos(currentTheta);
    float z = 0.5f * sin(currentTheta);
    glm::vec3 curr(x, -0.5, z);

    //nextTheta pos: (x1, -0.5, z1)
    float x1 = 0.5f * cos(nextTheta);
    float z1 = 0.5f * sin(nextTheta);
    glm::vec3 next(x1, -0.5, z1);
    makeCapTile(next, center, curr);

}
glm::vec3 Cone::calcNorm(glm::vec3& pt) {
    float xNorm = (2 * pt.x);
    float yNorm = -(1.f/4.f) * (2.f * pt.y - 1.f);
    float zNorm = (2 * pt.z);

    return glm::normalize(glm::vec3{ xNorm, yNorm, zNorm });
}

void Cone::makeSlopeTile(glm::vec3 topLeft,
                      glm::vec3 topRight,
                      glm::vec3 bottomLeft,
                      glm::vec3 bottomRight,
                      glm::vec2 uvTL, glm::vec2 uvTR, glm::vec2 uvBL, glm::vec2 uvBR) {
    // insertVec3(this->m_vertexData, topLeft);
    // insertVec3(this->m_vertexData, calcNorm(topLeft));
    // insertVec2(this->m_vertexData, uvTL);
    VertexPoint p1 = VertexPoint{
        topLeft,
        calcNorm(topLeft),
        uvTL
    };

    // insertVec3(this->m_vertexData, bottomRight);
    // insertVec3(this->m_vertexData, calcNorm(bottomRight));
    // insertVec2(this->m_vertexData, uvBR);
    VertexPoint p2 = VertexPoint{
        bottomRight,
        calcNorm(bottomRight),
        uvBR
    };

    // insertVec3(this->m_vertexData, bottomLeft);
    // insertVec3(this->m_vertexData, calcNorm(bottomLeft));
    // insertVec2(this->m_vertexData, uvBL);
    VertexPoint p3 = VertexPoint{
        bottomLeft,
        calcNorm(bottomLeft),
        uvBL
    };

    // insertVec3(this->m_vertexData, topLeft);
    // insertVec3(this->m_vertexData, calcNorm(topLeft));
    // insertVec2(this->m_vertexData, uvTL);
    VertexPoint p4 = VertexPoint{
        topLeft,
        calcNorm(topLeft),
        uvTL
    };

    // insertVec3(this->m_vertexData, topRight);
    // insertVec3(this->m_vertexData, calcNorm(topRight));
    // insertVec2(this->m_vertexData, uvTR);
    VertexPoint p5 = VertexPoint{
        topRight,
        calcNorm(topRight),
        uvTR
    };

    // insertVec3(this->m_vertexData, bottomRight);
    // insertVec3(this->m_vertexData, calcNorm(bottomRight));
    // insertVec2(this->m_vertexData, uvBR);
    VertexPoint p6 = VertexPoint{
        bottomRight,
        calcNorm(bottomRight),
        uvBR
    };

    calculateTriTangents(this->m_vertexData, &p1, &p2, &p3);
    calculateTriTangents(this->m_vertexData, &p4, &p5, &p6);
}

void Cone::makeSlopeSlice(float currentTheta, float nextTheta){
    // Task 9: create a single sloped face using your make
    //         tile function(s)
    // Note: think about how param 1 comes into play here!

    // u part of uvs
    float uLeft  = currentTheta / (2.0f * M_PI);
    float uRight = nextTheta / (2.0f * M_PI);

    for (int i = 0; i < m_param1; i++){
        float t0 = static_cast<float>(i) / m_param1;
        float t1 = static_cast<float>(i + 1) / m_param1;

        // set heights
        float y0 = 0.5f - t0;
        float y1 = 0.5f - t1;

        // set radiuses
        float r0 = 0.5f * t0;
        float r1 = 0.5f * t1;

        // v part of uvs
        float v0 = 1 - t0;
        float v1 = 1 - t1;

        glm::vec3 tl(r0 * std::cos(currentTheta), y0, r0 * std::sin(currentTheta));
        glm::vec3 tr(r0 * std::cos(nextTheta),    y0, r0 * std::sin(nextTheta));
        glm::vec3 bl(r1 * std::cos(currentTheta), y1, r1 * std::sin(currentTheta));
        glm::vec3 br(r1 * std::cos(nextTheta),    y1, r1 * std::sin(nextTheta));

        if (i == 0){ // top special case
            glm::vec3 tip(0.0f, 0.5f, 0.0f);

            glm::vec2 uvTip(0.5f * (uLeft + uRight), 1.0f);
            glm::vec2 uvBL(uLeft, v1);
            glm::vec2 uvBR(uRight, v1);

            // insertVec3(this->m_vertexData, tip);
            // insertVec3(this->m_vertexData, calcNorm(bl));
            // insertVec2(this->m_vertexData, uvTip);
            VertexPoint p1 = VertexPoint{
                tip,
                calcNorm(bl),
                uvTip
            };

            // insertVec3(this->m_vertexData, br);
            // insertVec3(this->m_vertexData, calcNorm(br));
            // insertVec2(this->m_vertexData, uvBR);
            VertexPoint p2 = VertexPoint{
                br,
                calcNorm(br),
                uvBR
            };

            // insertVec3(this->m_vertexData, bl);
            // insertVec3(this->m_vertexData, calcNorm(bl));
            // insertVec2(this->m_vertexData, uvBL);
            VertexPoint p3 = VertexPoint{
                bl,
                calcNorm(bl),
                uvBL
            };

            calculateTriTangents(this->m_vertexData, &p1, &p2, &p3);
        } else {
            glm::vec2 uvTL(uLeft, v0), uvTR(uRight, v0);
            glm::vec2 uvBL(uLeft, v1), uvBR(uRight, v1);

            makeSlopeTile(tl, tr, bl, br, uvTL, uvTR, uvBL, uvBR);
        }
    }
}

void Cone::makeWedge(float currentTheta, float nextTheta) {
    // Task 10: create a single wedge of the Cone using the
    //          makeCapSlice() and makeSlopeSlice() functions you
    //          implemented in Task 5
    makeCapSlice(currentTheta, nextTheta);
    makeSlopeSlice(currentTheta, nextTheta);
}

void Cone::setVertexData() {
    // Task 10: create a full cone using the makeWedge() function you
    //          just implemented
    // Note: think about how param 2 comes into play here!
    for (int i = 0; i < m_param2; i++){
        float thetaStep = glm::radians(360.f / m_param2);
        float currentTheta = i * thetaStep;
        float nextTheta = (i+1) * thetaStep;
        makeWedge(currentTheta, nextTheta);
    }
}

// Inserts a glm::vec3 into a vector of floats.
// This will come in handy if you want to take advantage of vectors to build your shape!
void Cone::insertVec3(std::vector<float> &data, glm::vec3 v) {
    data.push_back(v.x);
    data.push_back(v.y);
    data.push_back(v.z);
}

void Cone::insertVec2(std::vector<float> &data, glm::vec2 v) {
    data.push_back(v.x);
    data.push_back(v.y);
}

//make one seam along the side of the cone, and map the base to the unit uv square
glm::vec2 Cone::getConeUV(const glm::vec3 &p_os) {
    float u = 0.0f, v = 0.0f;

    u = p_os.x + 0.5f;
    v = p_os.z + 0.5f;

    return glm::vec2(u, v);
}
