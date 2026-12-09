#include "renderer.h"
#include <glm/gtx/transform.hpp>

void Renderer::init(){
    // placeholder texture for untextured shapes
    const GLubyte white[4] = {255, 255, 255, 255};
    glGenTextures(1, &m_defaultTexture);
    glBindTexture(GL_TEXTURE_2D, m_defaultTexture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, white);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glBindTexture(GL_TEXTURE_2D, 0);
}

void Renderer::cleanup(){
    glDeleteTextures(1, &m_defaultTexture);
    m_defaultTexture = 0;
}

void Renderer::renderScene(const RenderData& renderData, const GLuint m_shader,
                           const glm::mat4& view, const glm::mat4& proj,
                           const glm::vec4& clipPlane, GLuint targetFBO, const glm::vec2 screenSize, float time,
                           const SkinnedCharacter* character){
    // draw into the requested target (a portal's FBO, or Qt's default framebuffer)
    glBindFramebuffer(GL_FRAMEBUFFER, targetFBO);
    glViewport(0, 0, screenSize.x, screenSize.y);

    // clear screen
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);

    // Bind the shader
    glUseProgram(m_shader);

    // the scene shapes have no bones, so skinning is off until the character is drawn
    glUniform1i(glGetUniformLocation(m_shader, "useSkinning"), 0);

    // clip plane: an all-zero plane means "no clipping" (the main pass)
    glUniform4fv(glGetUniformLocation(m_shader, "clipPlane"), 1, &clipPlane[0]);
    if (clipPlane != glm::vec4(0.0f)) glEnable(GL_CLIP_DISTANCE0);
    else                              glDisable(GL_CLIP_DISTANCE0);

    // so textures work
    glUniform1i(glGetUniformLocation(m_shader, "texSampler"), 0);
    // so normal maps work
    glUniform1i(glGetUniformLocation(m_shader, "normSampler"), 1);

    // send all lights to frag
    int count = std::min(static_cast<int>(renderData.lights.size()), 8);
    glUniform1i(glGetUniformLocation(m_shader, "numLights"), count);

    for (int i = 0; i < count; i++) {
        const SceneLightData &light = renderData.lights[i];
        std::string prefix = "lights[" + std::to_string(i) + "].";

        glUniform1i(glGetUniformLocation(m_shader, (prefix + "type").c_str()), static_cast<int>(light.type));
        glUniform3fv(glGetUniformLocation(m_shader, (prefix + "color").c_str()), 1, &light.color[0]);
        glUniform3fv(glGetUniformLocation(m_shader, (prefix + "function").c_str()), 1, &light.function[0]);
        glUniform3fv(glGetUniformLocation(m_shader, (prefix + "pos").c_str()), 1, &glm::vec3(light.pos)[0]);
        glUniform3fv(glGetUniformLocation(m_shader, (prefix + "dir").c_str()), 1, &glm::vec3(light.dir)[0]);
        glUniform1f(glGetUniformLocation(m_shader, (prefix + "penumbra").c_str()), light.penumbra);
        glUniform1f(glGetUniformLocation(m_shader, (prefix + "angle").c_str()), light.angle);
    }

    // send camera pos to frag
    glm::vec4 camera_pos = inverse(view) * glm::vec4(0.0f, 0.0f, 0.0f, 1.0f);
    glUniform4fv(glGetUniformLocation(m_shader, "camera_pos"), 1, &camera_pos[0]);


    for (const RenderShapeData &shape : renderData.shapes){
        int amount = shape.primitive.instancer.amount;
        // bind vao
        glBindVertexArray(shape.primitive.vao);
        // send things to vert
        glUniformMatrix4fv(glGetUniformLocation(m_shader, "ctm"), 1, GL_FALSE, &shape.ctm[0][0]);
        glUniformMatrix4fv(glGetUniformLocation(m_shader, "inverse_ctm"), 1, GL_FALSE, &shape.inverse_ctm[0][0]);
        glUniformMatrix4fv(glGetUniformLocation(m_shader, "view"), 1, GL_FALSE, &view[0][0]);
        glUniformMatrix4fv(glGetUniformLocation(m_shader, "projection"), 1, GL_FALSE, &proj[0][0]);
        // send material to frag
        glUniform1f(glGetUniformLocation(m_shader, "ka"), renderData.globalData.ka);
        glUniform3fv(glGetUniformLocation(m_shader, "cAmbient"), 1, &glm::vec3(shape.primitive.material.cAmbient)[0]);
        glUniform1f(glGetUniformLocation(m_shader, "kd"), renderData.globalData.kd);
        glUniform3fv(glGetUniformLocation(m_shader, "cDiffuse"), 1, &glm::vec3(shape.primitive.material.cDiffuse)[0]);
        glUniform1f(glGetUniformLocation(m_shader, "ks"), renderData.globalData.ks);
        glUniform3fv(glGetUniformLocation(m_shader, "cSpecular"), 1, &glm::vec3(shape.primitive.material.cSpecular)[0]);
        glUniform1f(glGetUniformLocation(m_shader, "shininess"), shape.primitive.material.shininess);
        // send texture info to frag
        const SceneFileMap &texMap = shape.primitive.material.textureMap;
        if (texMap.isUsed && renderData.texture_cache.count(texMap.filename) && renderData.texture_cache.at(texMap.filename) != 0) {
            glUniform1i(glGetUniformLocation(m_shader, "useTexture"), 1);
            glUniform1f(glGetUniformLocation(m_shader, "repeatU"), texMap.repeatU);
            glUniform1f(glGetUniformLocation(m_shader, "repeatV"), texMap.repeatV);
            glUniform1f(glGetUniformLocation(m_shader, "blend"), shape.primitive.material.blend);

            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, renderData.texture_cache.at(texMap.filename));

            // send scrolling texture info to frag
            if (shape.primitive.material.textureMap.scrolling){
                glUniform1i(glGetUniformLocation(m_shader, "scrolling"), 1);
                glUniform1f(glGetUniformLocation(m_shader, "stepU"), texMap.stepU);
                glUniform1f(glGetUniformLocation(m_shader, "stepV"), texMap.stepV);
                glUniform1f(glGetUniformLocation(m_shader, "fps"), texMap.fps);
                glUniform1f(glGetUniformLocation(m_shader, "time"), time);
            } else {
                glUniform1i(glGetUniformLocation(m_shader, "scrolling"), 0);
            }
        } else {
            glUniform1i(glGetUniformLocation(m_shader, "useTexture"), 0);
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, m_defaultTexture);
            glUniform1i(glGetUniformLocation(m_shader, "scrolling"), 0);
        }
        // send normal map info to frag
        const SceneFileMap &normMap = shape.primitive.material.normalMap;
        if (normMap.isUsed && renderData.texture_cache.count(normMap.filename) && renderData.texture_cache.at(normMap.filename) != 0) {
            glUniform1i(glGetUniformLocation(m_shader, "useNormalMap"), 1);
            glUniform1f(glGetUniformLocation(m_shader, "repeatNormU"), normMap.repeatU);
            glUniform1f(glGetUniformLocation(m_shader, "repeatNormV"), normMap.repeatV);

            glActiveTexture(GL_TEXTURE1);
            glBindTexture(GL_TEXTURE_2D, renderData.texture_cache.at(normMap.filename));
        } else {
            glUniform1i(glGetUniformLocation(m_shader, "useNormalMap"), 0);
            glActiveTexture(GL_TEXTURE1);
            glBindTexture(GL_TEXTURE_2D, m_defaultTexture);
        }
        // turn off backface culling if necessary
        (shape.primitive.doubleSided) ? glDisable(GL_CULL_FACE) : glEnable(GL_CULL_FACE);
        // draw
        // // INSTANCING PARAMETERS
        // glBindBuffer(GL_ARRAY_BUFFER, shape.primitive.instanceVBO);
        // glEnableVertexAttribArray(5);
        // glVertexAttribPointer(5, 4, GL_FLOAT, GL_FALSE, sizeof(glm::mat4), reinterpret_cast<void*>(0));
        // glVertexAttribDivisor(5, 1);
        // glEnableVertexAttribArray(6);
        // glVertexAttribPointer(6, 4, GL_FLOAT, GL_FALSE, sizeof(glm::mat4), reinterpret_cast<void*>(1 * sizeof(glm::vec4)));
        // glVertexAttribDivisor(6, 1);
        // glEnableVertexAttribArray(7);
        // glVertexAttribPointer(7, 4, GL_FLOAT, GL_FALSE, sizeof(glm::mat4), reinterpret_cast<void*>(2 * sizeof(glm::vec4)));
        // glVertexAttribDivisor(7, 1);
        // glEnableVertexAttribArray(8);
        // glVertexAttribPointer(8, 4, GL_FLOAT, GL_FALSE, sizeof(glm::mat4), reinterpret_cast<void*>(3 * sizeof(glm::vec4)));
        // glVertexAttribDivisor(8, 1);
        // INSTANCED DRAW
        glDrawArraysInstanced(GL_TRIANGLES, 0, shape.primitive.numVertices, amount);
    }

    // the skinned character goes into every pass, so it also shows up through portals
    if (character != nullptr) renderCharacter(renderData, view, proj, clipPlane, *character);

    // unbind shader/vao
    glBindVertexArray(0);
    glUseProgram(0);

    // portal.vert doesn't write gl_ClipDistance, so never leave clipping on for later passes
    glDisable(GL_CLIP_DISTANCE0);
}

// ------------------- renderCharacter (linear blend skinning: draws the mesh that follows the skeleton)

void Renderer::renderCharacter(const RenderData& renderData,
                               const glm::mat4& view, const glm::mat4& proj,
                               const glm::vec4& clipPlane, const SkinnedCharacter& character){
    // nothing to draw until a .skin file is loaded
    if (character.vertexCount == 0) return;

    // he has his own shader program, so nothing that changes in the shapes' shader can break him
    GLuint shader = character.shader;
    glUseProgram(shader);

    // one matrix per joint: where the joint is now * undo where it was in the bind pose
    // (the shader array has room for 50, the wizard has 30)
    glUniformMatrix4fv(glGetUniformLocation(shader, "boneMatrices"),
                       character.skinMatrices.size(), GL_FALSE, &character.skinMatrices[0][0][0]);

    // a uniform belongs to one shader program, so the camera, the clip plane and the lights
    // that renderScene gave to the shapes' shader have to be given to this one too
    glm::vec4 camera_pos = inverse(view) * glm::vec4(0.0f, 0.0f, 0.0f, 1.0f);
    glUniformMatrix4fv(glGetUniformLocation(shader, "view"), 1, GL_FALSE, &view[0][0]);
    glUniformMatrix4fv(glGetUniformLocation(shader, "projection"), 1, GL_FALSE, &proj[0][0]);
    glUniform4fv(glGetUniformLocation(shader, "clipPlane"), 1, &clipPlane[0]);
    glUniform4fv(glGetUniformLocation(shader, "camera_pos"), 1, &camera_pos[0]);
    glUniform1f(glGetUniformLocation(shader, "ka"), renderData.globalData.ka);
    glUniform1f(glGetUniformLocation(shader, "ks"), renderData.globalData.ks);

    int count = std::min(static_cast<int>(renderData.lights.size()), 8);
    glUniform1i(glGetUniformLocation(shader, "numLights"), count);
    for (int i = 0; i < count; i++) {
        const SceneLightData &light = renderData.lights[i];
        std::string prefix = "lights[" + std::to_string(i) + "].";

        glUniform1i(glGetUniformLocation(shader, (prefix + "type").c_str()), static_cast<int>(light.type));
        glUniform3fv(glGetUniformLocation(shader, (prefix + "color").c_str()), 1, &light.color[0]);
        glUniform3fv(glGetUniformLocation(shader, (prefix + "function").c_str()), 1, &light.function[0]);
        glUniform3fv(glGetUniformLocation(shader, (prefix + "pos").c_str()), 1, &glm::vec3(light.pos)[0]);
        glUniform3fv(glGetUniformLocation(shader, (prefix + "dir").c_str()), 1, &glm::vec3(light.dir)[0]);
        glUniform1f(glGetUniformLocation(shader, (prefix + "penumbra").c_str()), light.penumbra);
        glUniform1f(glGetUniformLocation(shader, (prefix + "angle").c_str()), light.angle);
    }

    // his image
    glUniform1i(glGetUniformLocation(shader, "texSampler"), 0);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, character.texture);

    // sleeves, robes and the lantern are open shapes, so i can see their insides: draw both sides
    glDisable(GL_CULL_FACE);

    glBindVertexArray(character.vao);
    glDrawArrays(GL_TRIANGLES, 0, character.vertexCount);

    // back to hidden back faces and the placeholder texture for whatever gets drawn next
    glEnable(GL_CULL_FACE);
    glBindTexture(GL_TEXTURE_2D, m_defaultTexture);
}

void Renderer::renderPortals(const RenderData& renderData, const GLuint portalShader,
                             const glm::vec2 screenSize,
                             const glm::mat4& view, const glm::mat4& proj, float time,
                             const glm::vec4& clipPlane,
                             const ScenePortal* recursing, int sampleTarget){
    glUseProgram(portalShader);

    // inside a portal's view, portals behind the exit portal must be clipped like everything else
    glUniform4fv(glGetUniformLocation(portalShader, "clipPlane"), 1, &clipPlane[0]);
    if (clipPlane != glm::vec4(0.0f)) glEnable(GL_CLIP_DISTANCE0);
    else                              glDisable(GL_CLIP_DISTANCE0);

    // same for every portal this frame
    glUniformMatrix4fv(glGetUniformLocation(portalShader, "view"), 1, GL_FALSE, &view[0][0]);
    glUniformMatrix4fv(glGetUniformLocation(portalShader, "projection"), 1, GL_FALSE, &proj[0][0]);

    //////// COLORS FOR TESTING PURPOSES
    // test colors: in each linked pair, the lower id is blue and its partner is the complement (orange)
    const glm::vec3 portalColor(0.0f, 0.4f, 1.0f);
    glUniform3fv(glGetUniformLocation(portalShader, "portalColor"), 1, &portalColor[0]);
    ////////////////
    glUniform2f(glGetUniformLocation(portalShader, "screenSize"), screenSize.x, screenSize.y);

    glUniform1i(glGetUniformLocation(portalShader, "texSampler"), 0);     // fbo view on unit 0
    glUniform1i(glGetUniformLocation(portalShader, "overlaySampler"), 1); // overlay texture on unit 1
    glUniform1i(glGetUniformLocation(portalShader, "maskSampler"), 2);    // portal mask on unit 2

    // portals can be partly see-through (mask / overlay alpha), and the shader outputs premultiplied color.
    // keep the framebuffer's alpha untouched so the window itself doesn't become transparent.
    glEnable(GL_BLEND);
    glBlendFuncSeparate(GL_ONE, GL_ONE_MINUS_SRC_ALPHA, GL_ZERO, GL_ONE);

    // portals are single-sided quads
    glEnable(GL_CULL_FACE);

    for (const RenderShapeData &portal : renderData.portals){
        glBindVertexArray(portal.primitive.vao);

        // pick which of this portal's FBO textures to show, if any
        const ScenePortal &self = portal.primitive.portal;
        GLuint viewTexture = 0;
        if (recursing == nullptr) {
            // base case
            viewTexture = self.targets[0].m_fbo_texture;
        } else if (self.id == recursing->id && sampleTarget >= 0) {
            viewTexture = self.targets[sampleTarget].m_fbo_texture;   // next recursion level down
        }

        glUniform1i(glGetUniformLocation(portalShader, "hasView"), viewTexture != 0);
        glActiveTexture(GL_TEXTURE0);
        // keep a valid texture bound even when unused (avoids warning about texture 0)
        glBindTexture(GL_TEXTURE_2D, viewTexture != 0 ? viewTexture : m_defaultTexture);

        glUniformMatrix4fv(glGetUniformLocation(portalShader, "ctm"), 1, GL_FALSE, &portal.ctm[0][0]);
        glUniformMatrix4fv(glGetUniformLocation(portalShader, "inverse_ctm"), 1, GL_FALSE, &portal.inverse_ctm[0][0]);

        const ScenePortal &info = portal.primitive.portal;
        bool isSecond = info.linkedTo != -1 && info.id > info.linkedTo;
        glUniform1i(glGetUniformLocation(portalShader, "isSecond"), isSecond);
        glUniform1f(glGetUniformLocation(portalShader, "blend"), portal.primitive.portal.blend);

        // send texture info to frag
        const SceneFileMap &overlayMap = portal.primitive.material.textureMap;
        if (overlayMap.isUsed && renderData.texture_cache.count(overlayMap.filename) && renderData.texture_cache.at(overlayMap.filename) != 0) {
            glUniform1i(glGetUniformLocation(portalShader, "useTexture"), 1);
            glUniform1f(glGetUniformLocation(portalShader, "repeatU"), overlayMap.repeatU);
            glUniform1f(glGetUniformLocation(portalShader, "repeatV"), overlayMap.repeatV);

            glActiveTexture(GL_TEXTURE1);
            glBindTexture(GL_TEXTURE_2D, renderData.texture_cache.at(overlayMap.filename));

            // send scrolling texture info to frag
            if (portal.primitive.material.textureMap.scrolling){
                glUniform1i(glGetUniformLocation(portalShader, "scrolling"), 1);
                glUniform1f(glGetUniformLocation(portalShader, "stepU"), overlayMap.stepU);
                glUniform1f(glGetUniformLocation(portalShader, "stepV"), overlayMap.stepV);
                glUniform1f(glGetUniformLocation(portalShader, "fps"), overlayMap.fps);
                glUniform1f(glGetUniformLocation(portalShader, "time"), time);
            } else {
                glUniform1i(glGetUniformLocation(portalShader, "scrolling"), 0);
            }
        } else {
            glUniform1i(glGetUniformLocation(portalShader, "useTexture"), 0);
            glActiveTexture(GL_TEXTURE1);
            glBindTexture(GL_TEXTURE_2D, m_defaultTexture);
            glUniform1i(glGetUniformLocation(portalShader, "scrolling"), 0);
        }

        // send mask info to frag (black = portal view, white = background shows through)
        const std::string &maskFile = portal.primitive.portal.maskFile;
        bool useMask = !maskFile.empty() && renderData.texture_cache.count(maskFile) && renderData.texture_cache.at(maskFile) != 0;
        glUniform1i(glGetUniformLocation(portalShader, "useMask"), useMask);
        glActiveTexture(GL_TEXTURE2);
        glBindTexture(GL_TEXTURE_2D, useMask ? renderData.texture_cache.at(maskFile) : m_defaultTexture);

        glDrawArrays(GL_TRIANGLES, 0, portal.primitive.numVertices);
    }

    glDisable(GL_BLEND);

    // leave unit 0 active so later passes that assume it aren't affected
    glActiveTexture(GL_TEXTURE0);

    glBindVertexArray(0);
    glUseProgram(0);
    glDisable(GL_CLIP_DISTANCE0);
}
