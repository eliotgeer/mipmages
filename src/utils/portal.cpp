#include "portal.h"

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/constants.hpp>

Portal::Portal() {}

// helper method that finds portals by id
const RenderShapeData *Portal::findById(const std::vector<RenderShapeData> &portals, int id) {
    for (const RenderShapeData &p : portals) {
        if (p.primitive.portal.id == id) return &p;
    }
    return nullptr;
}

// helper method which constructs the view matrix for a portal
glm::mat4 Portal::viewMatrix(const glm::mat4 &view, const ScenePortal &enter, const ScenePortal &exit) {
    // order: inverse(exit.rigid) -> flip -> enter.rigid -> view
    // inverse(exit.rigid) takes points into the exit portal's local space
    // flip accounts for direction reversing as you look through a portal
    // enter.rigid puts the points into the enter portal's local space
    // view puts them into the player's view
    const glm::mat4 flip = glm::rotate(glm::mat4(1.0f), glm::pi<float>(), glm::vec3(0.0f, 1.0f, 0.0f));
    return view * enter.rigid * flip * glm::inverse(exit.rigid);
}

// calculates portal view matices for each level
std::vector<glm::mat4> Portal::levelViews(const glm::mat4 &playerView,
                                          const ScenePortal &enter, const ScenePortal &exit,
                                          int depth) {
    std::vector<glm::mat4> views(depth + 1);
    views[0] = playerView;
    for (int i = 1; i <= depth; i++) {
        views[i] = viewMatrix(views[i - 1], enter, exit);
    }
    return views;
}

// cameras sit behind the portal, so this makes sure that any object behind the portal (like a wall) won't block cameras
glm::vec4 Portal::clipPlane(const ScenePortal &exit, float offset) {
    glm::vec3 n = glm::normalize(glm::vec3(exit.rigid * glm::vec4(0.0f, 0.0f, 1.0f, 0.0f)));
    glm::vec3 p = glm::vec3(exit.rigid[3]);
    return glm::vec4(n, -glm::dot(n, p) - offset);
}
