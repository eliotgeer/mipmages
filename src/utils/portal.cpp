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

RenderShapeData Portal::makePortal(glm::vec3 translation, float angle, glm::vec3 rotation, glm::vec3 scale, int id){
    RenderShapeData new_portal;
    // glm::mat4's default constructor leaves it uninitialized, so start from identity
    new_portal.ctm = glm::mat4(1.0f);
    new_portal.ctm = glm::translate(new_portal.ctm, translation);
    new_portal.ctm = glm::rotate(new_portal.ctm, angle, rotation);
    new_portal.ctm = glm::scale(new_portal.ctm, scale);

    new_portal.inverse_ctm = glm::inverse(new_portal.ctm);

    new_portal.primitive.isPortal = true;
    new_portal.primitive.portal.blend = 0.7; // change to taste
    new_portal.primitive.portal.id = id;

    // strip scale from portal ctm (so it won't affect camera calculation)
    glm::mat4 rigid(1.0f);
    rigid[0] = glm::vec4(glm::normalize(glm::vec3(new_portal.ctm[0])), 0.0f); // local X axis
    rigid[1] = glm::vec4(glm::normalize(glm::vec3(new_portal.ctm[1])), 0.0f); // local Y axis
    rigid[2] = glm::vec4(glm::normalize(glm::vec3(new_portal.ctm[2])), 0.0f); // local Z axis (portal normal)
    rigid[3] = new_portal.ctm[3];
    new_portal.primitive.portal.rigid = rigid;

    return new_portal;
}
