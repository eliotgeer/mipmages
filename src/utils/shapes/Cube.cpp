#include "Cube.h"
#include <iostream>

void Cube::updateParams(int param1) {
    m_vertexData = std::vector<float>();
    m_param1 = param1;
    setVertexData();
}

void Cube::makeTile(glm::vec3 topLeft,
                    glm::vec3 topRight,
                    glm::vec3 bottomLeft,
                    glm::vec3 bottomRight,
                    float u0, float u1, float v0, float v1) {

    // normal will be the same for each point, but it has to point outward
    glm::vec3 edge1 = bottomLeft - topLeft;
    glm::vec3 edge2 = topRight - topLeft;
    glm::vec3 normal = glm::normalize(glm::cross(edge1, edge2));

    // Cube::insertVec3(this->m_vertexData, topLeft);
    // Cube::insertVec3(this->m_vertexData, normal);
    // Cube::insertVec2(this->m_vertexData, glm::vec2(u0, v0));
    VertexPoint p1 = VertexPoint{
        topLeft,
        normal,
        glm::vec2(u0, v0)
    };
    // Cube::insertVec3(this->m_vertexData, bottomLeft);
    // Cube::insertVec3(this->m_vertexData, normal);
    // Cube::insertVec2(this->m_vertexData, glm::vec2(u0, v1));
    VertexPoint p2 = VertexPoint{
        bottomLeft,
        normal,
        glm::vec2(u0, v1)
    };
    // Cube::insertVec3(this->m_vertexData, bottomRight);
    // Cube::insertVec3(this->m_vertexData, normal);
    // Cube::insertVec2(this->m_vertexData, glm::vec2(u1, v1));
    VertexPoint p3 = VertexPoint{
        bottomRight,
        normal,
        glm::vec2(u1, v1)
    };

    // Cube::insertVec3(this->m_vertexData, topLeft);
    // Cube::insertVec3(this->m_vertexData, normal);
    // Cube::insertVec2(this->m_vertexData, glm::vec2(u0, v0));
    VertexPoint p4 = VertexPoint{
        topLeft,
        normal,
        glm::vec2(u0, v0)
    };
    // Cube::insertVec3(this->m_vertexData, bottomRight);
    // Cube::insertVec3(this->m_vertexData, normal);
    // Cube::insertVec2(this->m_vertexData, glm::vec2(u1, v1));
    VertexPoint p5 = VertexPoint{
        bottomRight,
        normal,
        glm::vec2(u1, v1)
    };
    // Cube::insertVec3(this->m_vertexData, topRight);
    // Cube::insertVec3(this->m_vertexData, normal);
    // Cube::insertVec2(this->m_vertexData, glm::vec2(u1, v0));
    VertexPoint p6 = VertexPoint{
        topRight,
        normal,
        glm::vec2(u1, v0)
    };

    calculateTriTangents(this->m_vertexData, &p1, &p2, &p3);
    calculateTriTangents(this->m_vertexData, &p4, &p5, &p6);
}

void Cube::makeFace(glm::vec3 topLeft,
                    glm::vec3 topRight,
                    glm::vec3 bottomLeft,
                    glm::vec3 bottomRight) {
    for (int i = 0; i < m_param1; i++) {
        // Parametric step bounds for row (v)
        float v0 = static_cast<float>(i) / m_param1;
        float v1 = static_cast<float>(i + 1) / m_param1;

        for (int j = 0; j < m_param1; j++) {
            // Parametric step bounds for column (u)
            float u0 = static_cast<float>(j) / m_param1;
            float u1 = static_cast<float>(j + 1) / m_param1;

            // Interpolate top and bottom edges along X (u direction)
            glm::vec3 top_u0 = glm::mix(topLeft, topRight, u0);
            glm::vec3 top_u1 = glm::mix(topLeft, topRight, u1);
            glm::vec3 bot_u0 = glm::mix(bottomLeft, bottomRight, u0);
            glm::vec3 bot_u1 = glm::mix(bottomLeft, bottomRight, u1);

            // Interpolate vertically along Y (v direction) to get tile corners
            glm::vec3 tl = glm::mix(top_u0, bot_u0, v0);
            glm::vec3 tr = glm::mix(top_u1, bot_u1, v0);
            glm::vec3 bl = glm::mix(top_u0, bot_u0, v1);
            glm::vec3 br = glm::mix(top_u1, bot_u1, v1);

            Cube::makeTile(tl, tr, bl, br, u0, u1, 1.0f - v0, 1.0f - v1);
        }
    }

}

void Cube::setVertexData() {
    // Uncomment these lines for Task 2, then comment them out for Task 3:

    // makeTile(glm::vec3(-0.5f,  0.5f, 0.5f),
    //          glm::vec3( 0.5f,  0.5f, 0.5f),
    //          glm::vec3(-0.5f, -0.5f, 0.5f),
    //          glm::vec3( 0.5f, -0.5f, 0.5f));

    // Uncomment these lines for Task 3:

    makeFace(glm::vec3(-0.5f,  0.5f, 0.5f),
             glm::vec3( 0.5f,  0.5f, 0.5f),
             glm::vec3(-0.5f, -0.5f, 0.5f),
             glm::vec3( 0.5f, -0.5f, 0.5f));

    // Task 4: Use the makeFace() function to make all 6 sides of the cube
    makeFace(glm::vec3(-0.5f,  0.5f, -0.5f),
             glm::vec3(-0.5f,  0.5f, 0.5f),
             glm::vec3(-0.5f, -0.5f, -0.5f),
             glm::vec3(-0.5f, -0.5f, 0.5f));

    makeFace(glm::vec3(0.5f,  0.5f, -0.5f),
             glm::vec3(-0.5f,  0.5f, -0.5f),
             glm::vec3(0.5f, -0.5f, -0.5f),
             glm::vec3(-0.5f, -0.5f, -0.5f));

    makeFace(glm::vec3(0.5f,  0.5f, 0.5f),
             glm::vec3(0.5f,  0.5f, -0.5f),
             glm::vec3(0.5f, -0.5f, 0.5f),
             glm::vec3(0.5f, -0.5f, -0.5f));

    makeFace(glm::vec3(-0.5f,  0.5f, -0.5f),
             glm::vec3(0.5f,  0.5f, -0.5f),
             glm::vec3(-0.5f, 0.5f, 0.5f),
             glm::vec3(0.5f, 0.5f, 0.5f));

    makeFace(glm::vec3(-0.5f, -0.5f,  0.5f),
             glm::vec3( 0.5f, -0.5f,  0.5f),
             glm::vec3(-0.5f, -0.5f, -0.5f),
             glm::vec3( 0.5f, -0.5f, -0.5f));
}

// Inserts a glm::vec3 into a vector of floats.
// This will come in handy if you want to take advantage of vectors to build your shape!
void Cube::insertVec3(std::vector<float> &data, glm::vec3 v) {
    data.push_back(v.x);
    data.push_back(v.y);
    data.push_back(v.z);
}

void Cube::insertVec2(std::vector<float> &data, glm::vec2 v) {
    data.push_back(v.x);
    data.push_back(v.y);
}
