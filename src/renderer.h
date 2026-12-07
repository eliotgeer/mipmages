#ifndef RENDERER_H
#define RENDERER_H

#include "utils/sceneparser.h"
class Renderer {
public:
    Renderer() = default;
    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;

    void init();                      // shaders, uniform locations, FBOs
    void resize(int w, int h);        // rebuild screen-sized FBOs
    void renderScene(const RenderData& renderData, const GLuint m_shader,
                     const glm::mat4& view, const glm::mat4& proj,
                     const glm::vec4& clipPlane, GLuint targetFBO, const glm::vec2 screenSize, float time);
    void renderPortals(const RenderData& renderData, const GLuint portalShader, const glm::vec2 screenSize,
                       const glm::mat4& view, const glm::mat4& proj, float time,
                       const glm::vec4& clipPlane = glm::vec4(0.0f),
                       const ScenePortal* recursing = nullptr, int sampleTarget = 0);
    void cleanup();

private:
    // 1x1 white texture kept bound on unit 0 when a shape has no texture,
    // so the sampler never points at texture 0 (which macOS flags as unloadable)
    GLuint m_defaultTexture = 0;

    void drawShape(const RenderShapeData shape, const RenderData& renderData, const GLuint m_shader, const glm::mat4 &view, const glm::mat4 &proj, const glm::vec4 &clipPlane, GLuint targetFBO, const glm::vec2 screenSize, float time);
};

#endif // RENDERER_H
