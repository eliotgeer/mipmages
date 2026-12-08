#include "sceneparser.h"
#include "scenefilereader.h"
#include "utils/shapes/shape.h"
#include <QtGui/qimage.h>
#include <glm/gtx/transform.hpp>

#include <chrono>
#include <iostream>

bool SceneParser::parse(std::string filepath, RenderData &renderData) {
    ScenefileReader fileReader = ScenefileReader(filepath);
    bool success = fileReader.readJSON();
    if (!success) {
        return false;
    }

    // TODO: Use your Lab 5 code here
    renderData.globalData = fileReader.getGlobalData();
    renderData.cameraData = fileReader.getCameraData();

    SceneNode *root = fileReader.getRootNode();
    renderData.shapes.clear();

    glm::mat4 ctm(1.0f);

    // handle texture cashe (saving for later)
    std::unordered_map<std::string, GLuint> texture_cache;

    //handle vbo cashe
    std::unordered_map<std::string, std::vector<float>> vbo_cashe;

    parse_dfs(*root, renderData, ctm, texture_cache, vbo_cashe);

    for (RenderShapeData& shape : renderData.shapes){
        shape.inverse_ctm = glm::inverse(shape.ctm);
    }
    renderData.texture_cache = texture_cache;
    renderData.vbo_cashe = vbo_cashe;
    std::cout << "Casched " << renderData.texture_cache.size() << " total textures." << std::endl;
    std::cout << "Casched " << renderData.vbo_cashe.size() << " total meshes." << std::endl;

    return true;
}

void SceneParser::parse_dfs(SceneNode &graph, RenderData &renderData, glm::mat4 ctm,
                            std::unordered_map<std::string, GLuint> &texture_cache,
                            std::unordered_map<std::string, std::vector<GLfloat>> &vbo_cashe) {
    for (SceneTransformation *transform : graph.transformations){
        switch (transform->type) {
        case TransformationType::TRANSFORMATION_TRANSLATE:
            ctm = glm::translate(ctm, transform->translate);
            break;
        case TransformationType::TRANSFORMATION_ROTATE:
            ctm = glm::rotate(ctm, transform->angle, transform->rotate);
            break;
        case TransformationType::TRANSFORMATION_SCALE:
            ctm = glm::scale(ctm, transform->scale);
            break;
        case TransformationType::TRANSFORMATION_MATRIX:
            ctm = ctm*transform->matrix;
            break;
        }

    }
    for (ScenePrimitive *primitive : graph.primitives){
        RenderShapeData shape;
        shape.primitive = *primitive;

        // read image file for texture map
        if (shape.primitive.material.textureMap.isUsed){
            auto casched_file = texture_cache.find(shape.primitive.material.textureMap.filename);
            if (casched_file == texture_cache.end()){ // image not in casche

                texture_cache[shape.primitive.material.textureMap.filename] =
                    SceneParser::loadTexture(shape.primitive.material.textureMap.filename);

            }
        }

        // read image file for normal map
        if (shape.primitive.material.normalMap.isUsed){
            auto casched_file = texture_cache.find(shape.primitive.material.normalMap.filename);
            if (casched_file == texture_cache.end()){ // image not in casche

                texture_cache[shape.primitive.material.normalMap.filename] =
                    SceneParser::loadTexture(shape.primitive.material.normalMap.filename);

            }
        }
        // read image file for portal mask
        const std::string &maskFile = shape.primitive.portal.maskFile;
        if (!maskFile.empty() && texture_cache.find(maskFile) == texture_cache.end()){
            texture_cache[maskFile] = SceneParser::loadTexture(maskFile);
        }

        //for meshes
        if (shape.primitive.type == PrimitiveType::PRIMITIVE_MESH){
            shape.primitive.meshfile = primitive->meshfile;
        }

        // cashe mesh vbo
        std::string mesh_name = getMeshName(shape.primitive);
        if (vbo_cashe.find(mesh_name) == vbo_cashe.end()){ // mesh not in casche
            vbo_cashe[mesh_name] = initMeshVBO(shape.primitive);
        }

        shape.ctm = ctm;
        if (shape.primitive.isPortal){
            // strip scale from portal ctm (so it won't affect camera calculation)
            glm::mat4 rigid(1.0f);
            rigid[0] = glm::vec4(glm::normalize(glm::vec3(ctm[0])), 0.0f); // local X axis
            rigid[1] = glm::vec4(glm::normalize(glm::vec3(ctm[1])), 0.0f); // local Y axis
            rigid[2] = glm::vec4(glm::normalize(glm::vec3(ctm[2])), 0.0f); // local Z axis (portal normal)
            rigid[3] = ctm[3];
            shape.primitive.portal.rigid = rigid;

            renderData.portals.push_back(shape);
        } else {
            renderData.shapes.push_back(shape);
        }
    }

    for (SceneLight *light : graph.lights){
        SceneLightData r_light;
        r_light.angle = light->angle;
        r_light.color = light->color;

        r_light.function = light->function;

        r_light.height = light->height;
        r_light.width = light->width;

        r_light.id = light->id;
        r_light.penumbra = light->penumbra;
        r_light.type = light->type;

        r_light.dir = ctm * light->dir;
        r_light.pos = ctm * glm::vec4(0.0f, 0.0f, 0.0f, 1.0f);

        renderData.lights.push_back(r_light);
    }

    for (SceneNode *child : graph.children){
        parse_dfs(*child, renderData, ctm, texture_cache, vbo_cashe);
    }
}

GLuint SceneParser::loadTexture(const std::string &filepath) {
    QImage img(QString::fromStdString(filepath));
    if (img.isNull()) {
        std::cerr << "Failed to load texture: " << filepath << std::endl;
        return 0;
    }

    // 1. Convert to 32-bit RGBA and flip vertically (Qt origin is top-left; OpenGL is bottom-left)
    img = img.convertToFormat(QImage::Format_RGBA8888_Premultiplied).flipped(Qt::Vertical);

    // 2. Generate and bind OpenGL texture object
    GLuint texID = 0;
    glGenTextures(1, &texID);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texID);

    // 3. Upload pixel data to GPU
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, img.width(), img.height(), 0,
                 GL_RGBA, GL_UNSIGNED_BYTE, img.bits());

    // 4. Set wrapping (for repeatU / repeatV) and filtering parameters
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glGenerateMipmap(GL_TEXTURE_2D);

    glBindTexture(GL_TEXTURE_2D, 0);
    return texID;
}

std::string SceneParser::getMeshName(ScenePrimitive &primitive){
    switch (primitive.type) {
        case PrimitiveType::PRIMITIVE_CUBE: {return "cube";}
        case PrimitiveType::PRIMITIVE_CONE: {return "cone";}
        case PrimitiveType::PRIMITIVE_CYLINDER: {return "cylinder";}
        case PrimitiveType::PRIMITIVE_SPHERE: {return "sphere";}
        case PrimitiveType::PRIMITIVE_QUAD: {return "quad";}
        case PrimitiveType::PRIMITIVE_MESH: {return primitive.meshfile;}
        break;
    }
}

std::vector<GLfloat> SceneParser::initMeshVBO(ScenePrimitive &primitive){
    switch (primitive.type){
    case PrimitiveType::PRIMITIVE_CUBE: {return {-1.0f};}
        case PrimitiveType::PRIMITIVE_CONE: {return {-1.0f};}
        case PrimitiveType::PRIMITIVE_CYLINDER: {return {-1.0f};}
        case PrimitiveType::PRIMITIVE_SPHERE: {return {-1.0f};}
        case PrimitiveType::PRIMITIVE_QUAD: {return {-1.0f};}
        case PrimitiveType::PRIMITIVE_MESH: {
            // temporary vectors for parsing obj
            std::vector<glm::vec3> verts, norms, tans, bitans;
            std::vector<glm::vec2> uvs;

            if (MeshUtils::loadOBJ(primitive.meshfile.c_str(), verts, uvs, norms, tans, bitans)) {
                std::vector<GLfloat> interleaved;
                interleaved.reserve(verts.size() * 8);

                for (size_t i = 0; i < verts.size(); i++) {
                    interleaved.push_back(verts[i].x);
                    interleaved.push_back(verts[i].y);
                    interleaved.push_back(verts[i].z);

                    interleaved.push_back(norms[i].x);
                    interleaved.push_back(norms[i].y);
                    interleaved.push_back(norms[i].z);

                    interleaved.push_back(uvs[i].x);
                    interleaved.push_back(uvs[i].y);

                    interleaved.push_back(tans[i].x);
                    interleaved.push_back(tans[i].y);
                    interleaved.push_back(tans[i].z);

                    interleaved.push_back(bitans[i].x);
                    interleaved.push_back(bitans[i].y);
                    interleaved.push_back(bitans[i].z);
                }

                return interleaved;
            } else {
                return {-1.0f};
            }
        }
    }
}