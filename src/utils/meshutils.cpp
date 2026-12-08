#include "meshutils.h"
#include "glm/ext/quaternion_geometric.hpp"
#include "glm/ext/vector_float2.hpp"
#include "glm/ext/vector_float3.hpp"
#include "utils/shapes/shape.h"
#include <iostream>
#include <vector>

MeshUtils::MeshUtils() {}

bool MeshUtils::loadOBJ(const char *path,
                          std::vector<glm::vec3> &out_vertices,
                          std::vector<glm::vec2> &out_uvs,
                          std::vector<glm::vec3> &out_normals,
                          std::vector<glm::vec3> &out_tangents,
                          std::vector<glm::vec3> &out_bitangents) {
    FILE *file = std::fopen(path, "r");
    if (file == nullptr) {
        std::cerr << "Can't open file: " << path << std::endl;
        return false;
    }

    out_vertices.clear();
    out_uvs.clear();
    out_normals.clear();

    out_tangents.clear();
    out_bitangents.clear();

    std::vector<glm::vec3> temp_vertices;
    std::vector<glm::vec2> temp_uvs;
    std::vector<glm::vec3> temp_normals;

    // std::vector<glm::vec3> temp_tangents;
    // std::vector<glm::vec3> temp_bitangents;

    char lineHeader[128];
    while (fscanf(file, "%127s", lineHeader) != EOF) {
        if (strcmp(lineHeader, "v") == 0) {
            glm::vec3 vertex;
            fscanf(file, "%f %f %f\n", &vertex.x, &vertex.y, &vertex.z);
            temp_vertices.push_back(vertex);
        } else if (strcmp(lineHeader, "vt") == 0) {
            glm::vec2 uv;
            fscanf(file, "%f %f\n", &uv.x, &uv.y);
            temp_uvs.push_back(uv);
        } else if (strcmp(lineHeader, "vn") == 0) {
            glm::vec3 normal;
            fscanf(file, "%f %f %f\n", &normal.x, &normal.y, &normal.z);
            temp_normals.push_back(normal);
        } else if (strcmp(lineHeader, "f") == 0) {
            char lineBuffer[512];
            if (!fgets(lineBuffer, sizeof(lineBuffer), file)) break;

            // Parse up to 4 vertices per face (supports triangles and quads)
            std::vector<int> vIdx, vtIdx, vnIdx;
            char *token = strtok(lineBuffer, " \t\r\n");
            while (token != nullptr) {
                int v = 0, vt = 0, vn = 0;
                if (sscanf(token, "%d/%d/%d", &v, &vt, &vn) == 3) {
                    // v/vt/vn
                } else if (sscanf(token, "%d//%d", &v, &vn) == 2) {
                    // v//vn
                } else if (sscanf(token, "%d/%d", &v, &vt) == 2) {
                    // v/vt
                } else if (sscanf(token, "%d", &v) == 1) {
                    // v
                }
                if (v != 0) {
                    vIdx.push_back(v);
                    vtIdx.push_back(vt);
                    vnIdx.push_back(vn);
                }
                token = strtok(nullptr, " \t\r\n");
            }

            // Fan-triangulate polygon (1 triangle for 3 verts, 2 triangles for 4 verts)
            for (size_t i = 1; i + 1 < vIdx.size(); i++) {
                int corners[3] = {0, static_cast<int>(i), static_cast<int>(i + 1)};

                glm::vec3 triPos[3];
                for (int c = 0; c < 3; c++) {
                    int idx = vIdx[corners[c]];
                    int resolved = (idx < 0) ? static_cast<int>(temp_vertices.size()) + idx : idx - 1;
                    triPos[c] = temp_vertices[resolved];
                }

                // Fallback flat face normal if file omitted vn
                glm::vec3 faceNormal = glm::normalize(glm::cross(triPos[1] - triPos[0], triPos[2] - triPos[0]));

                glm::vec2 triUV[3]; // KEEPS TRACK OF UVS FOR TANGENT BITANGENT CALCULATIONS
                for (int c = 0; c < 3; c++) {
                    out_vertices.push_back(triPos[c]);

                    int uvI = vtIdx[corners[c]];
                    if (uvI != 0 && !temp_uvs.empty()) {
                        int resolvedUV = (uvI < 0) ? static_cast<int>(temp_uvs.size()) + uvI : uvI - 1;
                        out_uvs.push_back(temp_uvs[resolvedUV]);
                        triUV[c] = temp_uvs[resolvedUV];
                    } else {
                        out_uvs.push_back(glm::vec2(0.0f, 0.0f));
                        triUV[c] = glm::vec2(0.0f, 0.0f);
                    }

                    int normI = vnIdx[corners[c]];
                    if (normI != 0 && !temp_normals.empty()) {
                        int resolvedN = (normI < 0) ? static_cast<int>(temp_normals.size()) + normI : normI - 1;
                        out_normals.push_back(temp_normals[resolvedN]);
                    } else {
                        out_normals.push_back(faceNormal);
                    }
                }

                // CALCULATE TANGENT AND BITANGENT
                glm::vec3 edge1 = triPos[1] - triPos[0];
                glm::vec3 edge2 = triPos[2] - triPos[0];
                glm::vec2 deltaUV1 = triUV[1] - triUV[0];
                glm::vec2 deltaUV2 = triUV[2] - triUV[0];
                float f = 1.0f / (deltaUV1.x * deltaUV2.y - deltaUV2.x * deltaUV1.y);
                glm::vec3 tangent;
                glm::vec3 bitangent;
                tangent.x = f * (deltaUV2.y * edge1.x - deltaUV1.y * edge2.x);
                tangent.y = f * (deltaUV2.y * edge1.y - deltaUV1.y * edge2.y);
                tangent.z = f * (deltaUV2.y * edge1.z - deltaUV1.y * edge2.z);
                tangent = glm::normalize(tangent);
                bitangent.x = f * (-deltaUV2.x * edge1.x + deltaUV1.x * edge2.x);
                bitangent.y = f * (-deltaUV2.x * edge1.y + deltaUV1.x * edge2.y);
                bitangent.z = f * (-deltaUV2.x * edge1.z + deltaUV1.x * edge2.z);
                bitangent = glm::normalize(bitangent);

                out_tangents.push_back(tangent);
                out_tangents.push_back(tangent);
                out_tangents.push_back(tangent);
                out_bitangents.push_back(tangent);
                out_bitangents.push_back(tangent);
                out_bitangents.push_back(tangent);
            }
        } else {
            char discard[1024];
            fgets(discard, sizeof(discard), file);
        }
    }

    // fit mesh into a unit cube centered at the origin
    if (!out_vertices.empty()) {
        glm::vec3 minP = out_vertices[0], maxP = out_vertices[0];
        for (const glm::vec3 &v : out_vertices) {
            minP = glm::min(minP, v);
            maxP = glm::max(maxP, v);
        }
        glm::vec3 center = (minP + maxP) * 0.5f;
        glm::vec3 extent = maxP - minP;
        float longest = std::max(extent.x, std::max(extent.y, extent.z));
        float s = (longest > 0.0f) ? 1.0f / longest : 1.0f;

        for (glm::vec3 &v : out_vertices) {
            v = (v - center) * s;
        }
    }

    fclose(file);
    return !out_vertices.empty();
}
