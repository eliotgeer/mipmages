#include "Sphere.h"
#include "glm/ext/scalar_constants.hpp"

void Sphere::updateParams(int param1, int param2) {
    m_vertexData = std::vector<float>();
    (param1 > 1) ? m_param1 = param1 : m_param2 = 2;
    (param2 > 2) ? m_param2 = param2 : m_param2 = 3;
    setVertexData();
}

void Sphere::makeTile(glm::vec3 topLeft,
                      glm::vec3 topRight,
                      glm::vec3 bottomLeft,
                      glm::vec3 bottomRight) {
    // Task 5: Implement the makeTile() function for a Sphere
    // Note: this function is very similar to the makeTile() function for Cube,
    //       but the normals are calculated in a different way!

    // insertVec3(this->m_vertexData, topLeft);
    // insertVec3(this->m_vertexData, glm::normalize(topLeft));
    // insertVec2(this->m_vertexData, getSphereUV(topLeft));
    VertexPoint p1 = VertexPoint{
        topLeft,
        glm::normalize(topLeft),
        getSphereUV(topLeft)
    };
    // insertVec3(this->m_vertexData, bottomLeft);
    // insertVec3(this->m_vertexData, glm::normalize(bottomLeft));
    // insertVec2(this->m_vertexData, getSphereUV(bottomLeft));
    VertexPoint p2 = VertexPoint{
        bottomLeft,
        glm::normalize(bottomLeft),
        getSphereUV(bottomLeft)
    };
    // insertVec3(this->m_vertexData, bottomRight);
    // insertVec3(this->m_vertexData, glm::normalize(bottomRight));
    // insertVec2(this->m_vertexData, getSphereUV(bottomRight));
    VertexPoint p3 = VertexPoint{
        bottomRight,
        glm::normalize(bottomRight),
        getSphereUV(bottomRight)
    };

    // insertVec3(this->m_vertexData, topLeft);
    // insertVec3(this->m_vertexData, glm::normalize(topLeft));
    // insertVec2(this->m_vertexData, getSphereUV(topLeft));
    VertexPoint p4 = VertexPoint{
        topLeft,
        glm::normalize(topLeft),
        getSphereUV(topLeft)
    };
    // insertVec3(this->m_vertexData, bottomRight);
    // insertVec3(this->m_vertexData, glm::normalize(bottomRight));
    // insertVec2(this->m_vertexData, getSphereUV(bottomRight));
    VertexPoint p5 = VertexPoint{
        bottomRight,
        glm::normalize(bottomRight),
        getSphereUV(bottomRight)
    };
    // insertVec3(this->m_vertexData, topRight);
    // insertVec3(this->m_vertexData, glm::normalize(topRight));
    // insertVec2(this->m_vertexData, getSphereUV(topRight));
    VertexPoint p6 = VertexPoint{
        topRight,
        glm::normalize(topRight),
        getSphereUV(topRight)
    };

    calculateTriTangents(this->m_vertexData, &p1, &p2, &p3);
    calculateTriTangents(this->m_vertexData, &p4, &p5, &p6);
}

void Sphere::makeWedge(float currentTheta, float nextTheta) {
    // Task 6: create a single wedge of the sphere using the
    //         makeTile() function you implemented in Task 5
    // Note: think about how param 1 comes into play here!
    for (int i = 0; i < m_param1; i++){
        float phi1 = glm::pi<float>() * (static_cast<float>(i) / m_param1);
        float phi0 = glm::pi<float>() * (static_cast<float>(i + 1) / m_param1);

        glm::vec3 tl(0.5f * std::sin(phi0) * std::cos(currentTheta), 0.5f * std::cos(phi0), 0.5f * std::sin(phi0) * std::sin(currentTheta));
        glm::vec3 tr(0.5f * std::sin(phi0) * std::cos(nextTheta), 0.5f * std::cos(phi0), 0.5f * std::sin(phi0) * std::sin(nextTheta));
        glm::vec3 bl(0.5f * std::sin(phi1) * std::cos(currentTheta), 0.5f * std::cos(phi1), 0.5f * std::sin(phi1) * std::sin(currentTheta));
        glm::vec3 br(0.5f * std::sin(phi1) * std::cos(nextTheta), 0.5f * std::cos(phi1), 0.5f * std::sin(phi1) * std::sin(nextTheta));

        float uLeft  = 1.0f - (currentTheta / (2.0f * M_PI));
        float uRight = 1.0f - (nextTheta / (2.0f * M_PI));

        float vTop = 1.0f - static_cast<float>(i) / m_param1;
        float vBot = 1.0f - static_cast<float>(i + 1) / m_param1;

        makeTile(tl, tr, bl, br);
    }
}

void Sphere::makeSphere() {
    // Task 7: create a full sphere using the makeWedge() function you
    //         implemented in Task 6
    // Note: think about how param 2 comes into play here!
    for (int i = 0; i < m_param2; i++){
        float thetaStep = glm::radians(360.f / m_param2);
        float currentTheta = i * thetaStep;
        float nextTheta = (i+1) * thetaStep;
        makeWedge(currentTheta, nextTheta);
    }
}

void Sphere::setVertexData() {
    // Uncomment these lines to make a wedge for Task 6, then comment them out for Task 7:

    // float thetaStep = glm::radians(360.f / m_param2);
    // float currentTheta = 0 * thetaStep;
    // float nextTheta = 1 * thetaStep;
    // makeWedge(currentTheta, nextTheta);

    // Uncomment these lines to make sphere for Task 7:

    makeSphere();
}

// Inserts a glm::vec3 into a vector of floats.
// This will come in handy if you want to take advantage of vectors to build your shape!
void Sphere::insertVec3(std::vector<float> &data, glm::vec3 v) {
    data.push_back(v.x);
    data.push_back(v.y);
    data.push_back(v.z);
}

void Sphere::insertVec2(std::vector<float> &data, glm::vec2 v) {
    data.push_back(v.x);
    data.push_back(v.y);
}

//split the sphere up by placing a seam at each pole
glm::vec2 Sphere::getSphereUV(const glm::vec3 &p_os) {
    // 1. Calculate azimuthal angle shifted 180 degrees
    float theta = std::atan2(-p_os.z, -p_os.x);

    // 2. Map theta to u in [0, 1]
    float u = 0.5f - (theta / (2.0f * M_PI));

    // 3. Calculate polar angle phi in [-pi/2, pi/2] relative to Y-axis
    float phi = std::asin(glm::clamp(p_os.y / 0.5f, -1.0f, 1.0f));

    // 4. Map phi to v in [0, 1]
    float v = (phi / M_PI) + 0.5f;

    return glm::vec2(u, v);
}