#pragma once

#include "scenedata.h"
#include <unordered_map>
#include <vector>
#include <string>
#include <GL/glew.h>
#include "meshutils.h"

// Struct which contains data for a single primitive, to be used for rendering
struct RenderShapeData {
    ScenePrimitive primitive;
    glm::mat4 ctm; // the cumulative transformation matrix
    glm::mat4 inverse_ctm; // precomputed inverse ctm
};

// Struct which contains all the data needed to render a scene
struct RenderData {
    SceneGlobalData globalData;
    SceneCameraData cameraData;

    std::vector<SceneLightData> lights;
    std::vector<RenderShapeData> shapes;
    std::vector<RenderShapeData> portals;

    std::unordered_map<std::string, GLuint> texture_cache; // store images for textures
    std::unordered_map<std::string, std::vector<GLfloat>> vbo_cashe; // precompute vbos for each object
};

class SceneParser {
public:
    // Parse the scene and store the results in renderData.
    // @param filepath    The path of the scene file to load.
    // @param renderData  On return, this will contain the metadata of the loaded scene.
    // @return            A boolean value indicating whether the parse was successful.
    static bool parse(std::string filepath, RenderData &renderData);
    static void parse_dfs(SceneNode &graph, RenderData &renderData, glm::mat4 ctm,
                          std::unordered_map<std::string, GLuint> &texture_cache,
                          std::unordered_map<std::string, std::vector<GLfloat> > &vbo_cashe);

    // loading textures
    static GLuint loadTexture(const std::string &filepath);

    //helper for vbo_cashe
    static std::string getMeshName(ScenePrimitive &primative);
    static std::vector<GLfloat> initMeshVBO(ScenePrimitive &primitive);
};
