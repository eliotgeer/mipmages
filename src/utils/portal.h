#ifndef PORTAL_H
#define PORTAL_H

#include "sceneparser.h"
#include <glm/glm.hpp>
#include <vector>

class Portal
{
public:
    Portal();

    static const RenderShapeData *findById(const std::vector<RenderShapeData> &portals, int id);
    static glm::mat4 viewMatrix(const glm::mat4 &view, const ScenePortal &enter, const ScenePortal &exit);
    static std::vector<glm::mat4> levelViews(const glm::mat4 &playerView,
                                             const ScenePortal &enter, const ScenePortal &exit,
                                             int depth);
    static glm::vec4 clipPlane(const ScenePortal &exit, float offset = 1e-3f);
    static RenderShapeData makePortal(glm::vec3 translation, float angle, glm::vec3 rotation, glm::vec3 scale, int id);
};

#endif // PORTAL_H
