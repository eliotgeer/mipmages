#include "Cylinder.h"

void Cylinder::updateParams(int param1, int param2) {
    m_vertexData = std::vector<float>();
    m_param1 = param1;
    (param2 > 2) ? m_param2 = param2 : m_param2 = 3;
    setVertexData();
}

void Cylinder::makeCapTile(glm::vec3 v1,
                           glm::vec3 v2,
                           glm::vec3 v3,
                           glm::vec3 normal, bool isTop) {
    // insertVec3(this->m_vertexData, v1);
    // insertVec3(this->m_vertexData, normal);
    // insertVec2(this->m_vertexData, getCapUV(v1, isTop));
    VertexPoint p1 = VertexPoint{
        v1,
        normal,
        getCapUV(v1, isTop)
    };

    // insertVec3(this->m_vertexData, v2);
    // insertVec3(this->m_vertexData, normal);
    // insertVec2(this->m_vertexData, getCapUV(v2, isTop));
    VertexPoint p2 = VertexPoint{
        v2,
        normal,
        getCapUV(v2, isTop)
    };

    // insertVec3(this->m_vertexData, v3);
    // insertVec3(this->m_vertexData, normal);
    // insertVec2(this->m_vertexData, getCapUV(v3, isTop));
    VertexPoint p3 = VertexPoint{
        v3,
        normal,
        getCapUV(v3, isTop)
    };

    calculateTriTangents(this->m_vertexData, &p1, &p2, &p3);
}

void Cylinder::makeCapSlice(float currentTheta, float nextTheta, bool isTop) {
    float r = 0.5f;
    float y = isTop ? 0.5f : -0.5f;
    glm::vec3 normal = isTop ? glm::vec3(0, 1, 0) : glm::vec3(0, -1, 0);

    glm::vec3 center(0, y, 0);
    glm::vec3 curr(r * std::cos(currentTheta), y, r * std::sin(currentTheta));
    glm::vec3 next(r * std::cos(nextTheta),    y, r * std::sin(nextTheta));

    if (isTop) {
        // Counter-clockwise when looking down from +Y
        makeCapTile(curr, center, next, normal, isTop);
    } else {
        // Counter-clockwise when looking up from -Y
        makeCapTile(next, center, curr, normal, isTop);
    }
}

glm::vec3 Cylinder::calcNorm(glm::vec3& pt) {
    return glm::normalize(glm::vec3(pt.x, 0.0f, pt.z));
}

void Cylinder::makeSlopeTile(glm::vec3 topLeft,
                             glm::vec3 topRight,
                             glm::vec3 bottomLeft,
                             glm::vec3 bottomRight,
                             glm::vec2 uvTL, glm::vec2 uvTR, glm::vec2 uvBL, glm::vec2 uvBR) {
    // Counter-clockwise when viewed from outside the cylinder
    // insertVec3(this->m_vertexData, topLeft);
    // insertVec3(this->m_vertexData, calcNorm(topLeft));
    // insertVec2(this->m_vertexData, uvTL);
    VertexPoint p1 = VertexPoint{
        topLeft,
        calcNorm(topLeft),
        uvTL
    };
    // insertVec3(this->m_vertexData, bottomLeft);
    // insertVec3(this->m_vertexData, calcNorm(bottomLeft));
    // insertVec2(this->m_vertexData, uvBL);
    VertexPoint p2 = VertexPoint{
        bottomLeft,
        calcNorm(bottomLeft),
        uvBL
    };
    // insertVec3(this->m_vertexData, bottomRight);
    // insertVec3(this->m_vertexData, calcNorm(bottomRight));
    // insertVec2(this->m_vertexData, uvBR);
    VertexPoint p3 = VertexPoint{
        bottomRight,
        calcNorm(bottomRight),
        uvBR
    };

    // insertVec3(this->m_vertexData, topLeft);
    // insertVec3(this->m_vertexData, calcNorm(topLeft));
    // insertVec2(this->m_vertexData, uvTL);
    VertexPoint p4 = VertexPoint{
        topLeft,
        calcNorm(topLeft),
        uvTL
    };
    // insertVec3(this->m_vertexData, bottomRight);
    // insertVec3(this->m_vertexData, calcNorm(bottomRight));
    // insertVec2(this->m_vertexData, uvBR);
    VertexPoint p5 = VertexPoint{
        bottomRight,
        calcNorm(bottomRight),
        uvBR
    };
    // insertVec3(this->m_vertexData, topRight);
    // insertVec3(this->m_vertexData, calcNorm(topRight));
    // insertVec2(this->m_vertexData, uvTR);
    VertexPoint p6 = VertexPoint{
        topRight,
        calcNorm(topRight),
        uvTR
    };

    calculateTriTangents(this->m_vertexData, &p1, &p2, &p3);
    calculateTriTangents(this->m_vertexData, &p4, &p5, &p6);
}

void Cylinder::makeSlopeSlice(float currentTheta, float nextTheta) {
    float r = 0.5f;

    float uLeft  = nextTheta / (2.0f * M_PI);
    float uRight = currentTheta / (2.0f * M_PI);

    for (int i = 0; i < m_param1; i++) {
        float t0 = static_cast<float>(i) / m_param1;
        float t1 = static_cast<float>(i + 1) / m_param1;

        float y0 = 0.5f - t0;
        float y1 = 0.5f - t1;

        float v0 = 1 - t0;
        float v1 = 1 - t1;

        // nextTheta is on the viewer's left, currentTheta is on the viewer's right
        glm::vec3 tl(r * std::cos(nextTheta),    y0, r * std::sin(nextTheta));
        glm::vec3 tr(r * std::cos(currentTheta), y0, r * std::sin(currentTheta));
        glm::vec3 bl(r * std::cos(nextTheta),    y1, r * std::sin(nextTheta));
        glm::vec3 br(r * std::cos(currentTheta), y1, r * std::sin(currentTheta));

        glm::vec2 uvTL(uLeft, v0), uvTR(uRight, v0);
        glm::vec2 uvBL(uLeft, v1), uvBR(uRight, v1);

        makeSlopeTile(tl, tr, bl, br, uvTL, uvTR, uvBL, uvBR);
    }
}

void Cylinder::makeWedge(float currentTheta, float nextTheta) {
    makeCapSlice(currentTheta, nextTheta, true);  // Top cap
    makeCapSlice(currentTheta, nextTheta, false); // Bottom cap
    makeSlopeSlice(currentTheta, nextTheta);      // Side wall
}

void Cylinder::setVertexData() {
    // TODO for Project 5: Lights, Camera
    for (int i = 0; i < m_param2; i++){
        float thetaStep = glm::radians(360.f / m_param2);
        float currentTheta = i * thetaStep;
        float nextTheta = (i+1) * thetaStep;
        makeWedge(currentTheta, nextTheta);
    }
}

// Inserts a glm::vec3 into a vector of floats.
// This will come in handy if you want to take advantage of vectors to build your shape!
void Cylinder::insertVec3(std::vector<float> &data, glm::vec3 v) {
    data.push_back(v.x);
    data.push_back(v.y);
    data.push_back(v.z);
}

void Cylinder::insertVec2(std::vector<float> &data, glm::vec2 v) {
    data.push_back(v.x);
    data.push_back(v.y);
}

// // make one seam along the side of the cylinder, then map the two caps to the unit uv square
// glm::vec2 Cylinder::getBodyUV(const glm::vec3 &p_os) {
//     float u = 0.0f, v = 0.0f;

//     // Top cap (y = 0.5)
//     if (std::abs(p_os.y - 0.5f) < 1e-4f) {
//         u = p_os.x + 0.5f;
//         v = 0.5f - p_os.z;
//     }
//     // Bottom cap (y = -0.5)
//     else if (std::abs(p_os.y + 0.5f) < 1e-4f) {
//         u = p_os.x + 0.5f;
//         v = p_os.z + 0.5f;
//     }
//     // Curved barrel body
//     else {
//         // Shift seam 180 degrees to the back
//         float theta = std::atan2(-p_os.z, -p_os.x);
//         u = 0.5f - (theta / (2.0f * M_PI));
//         v = p_os.y + 0.5f;
//     }

//     return glm::vec2(u, v);
// }

glm::vec2 Cylinder::getCapUV(const glm::vec3 &p, bool isTop) {
    return isTop ? glm::vec2(p.x + 0.5f, 0.5f - p.z)
                 : glm::vec2(p.x + 0.5f, p.z + 0.5f);
}
