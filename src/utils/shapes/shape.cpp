#include "shape.h"

Shape::Shape() {
}

void Shape::calculateTriTangents(std::vector<float> &data, VertexPoint *p1, VertexPoint *p2, VertexPoint *p3) {
    auto tangentBitangent = [](VertexPoint &p1, VertexPoint &p2, VertexPoint &p3) -> void{
        glm::vec3 edge1 = p2.point - p1.point;
        glm::vec3 edge2 = p3.point - p1.point;
        glm::vec2 deltaUV1 = p2.uv - p1.uv;
        glm::vec2 deltaUV2 = p3.uv - p1.uv;
        float f = 1.0f / (deltaUV1.x * deltaUV2.y - deltaUV2.x * deltaUV1.y);
        p1.tangent.x = f * (deltaUV2.y * edge1.x - deltaUV1.y * edge2.x);
        p1.tangent.y = f * (deltaUV2.y * edge1.y - deltaUV1.y * edge2.y);
        p1.tangent.z = f * (deltaUV2.y * edge1.z - deltaUV1.y * edge2.z);
        p1.tangent = glm::normalize(p1.tangent);
        p1.bitangent.x = f * (-deltaUV2.x * edge1.x + deltaUV1.x * edge2.x);
        p1.bitangent.y = f * (-deltaUV2.x * edge1.y + deltaUV1.x * edge2.y);
        p1.bitangent.z = f * (-deltaUV2.x * edge1.z + deltaUV1.x * edge2.z);
        p1.bitangent = glm::normalize(p1.bitangent);
    };

    tangentBitangent(*p1, *p2, *p3); // P1 TANGENT BITANGENT
    insertVertexPoint(data, *p1);
    tangentBitangent(*p2, *p3, *p1); // P2 TANGENT BITANGENT
    insertVertexPoint(data, *p2);
    tangentBitangent(*p3, *p1, *p2); // P3 TANGENT BITANGENT
    insertVertexPoint(data, *p3);
}

void Shape::insertVertexPoint(std::vector<float> &data, VertexPoint vertexPoint) {
    insertVec3(data, vertexPoint.point);
    insertVec3(data, vertexPoint.normal);
    insertVec2(data, vertexPoint.uv);
    insertVec3(data, vertexPoint.tangent);
    insertVec3(data, vertexPoint.bitangent);
}

void Shape::insertVec3(std::vector<float> &data, glm::vec3 v) {
    data.push_back(v.x);
    data.push_back(v.y);
    data.push_back(v.z);
}

void Shape::insertVec2(std::vector<float> &data, glm::vec2 v) {
    data.push_back(v.x);
    data.push_back(v.y);
}