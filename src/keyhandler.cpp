#include "keyhandler.h"

KeyHandler::KeyHandler() {}

void KeyHandler::updateCameraPos(Camera &camera, std::unordered_map<Qt::Key, bool> &key_map, float deltaTime){
    float dist = 5.0f * deltaTime;
    glm::vec3 look = glm::normalize(glm::vec3(camera.scd.look));
    glm::vec3 up   = glm::normalize(glm::vec3(camera.scd.up));
    glm::vec3 right = glm::normalize(glm::cross(look, up));
    glm::vec3 worldUp(0.0f, 1.0f, 0.0f);

    glm::vec3 displacement(0.0f);
    if (key_map[Qt::Key_W]){
        // translate the camera in the direction of the look vector
        displacement += look;
    }
    if (key_map[Qt::Key_S]){
        // translate the camera in the OPPOSITE direction of the look vector
        displacement -= look;
    }
    if (key_map[Qt::Key_A]){
        // translate the camera left
        displacement -= right;
    }
    if (key_map[Qt::Key_D]){
        // translate the camera right
        displacement += right;
    }
    if (key_map[Qt::Key_Space]){
        // translate the camera along (0, 1, 0)
        displacement += worldUp;
    }
    if (key_map[Qt::Key_Control]){
        // translate the camera along (0, -1, 0)
        displacement -= worldUp;
    }

    if (glm::length(displacement) > 0.0f) {
        camera.translate(glm::normalize(displacement) * dist);
    }
}

glm::vec3 rotateVector(const glm::vec3 &v, const glm::vec3 &axis, float theta) {
    glm::vec3 k = glm::normalize(axis);
    float cosTheta = std::cos(theta);
    float sinTheta = std::sin(theta);

    return v * cosTheta
           + glm::cross(k, v) * sinTheta
           + k * glm::dot(k, v) * (1.0f - cosTheta);
}

void KeyHandler::updateCameraRot(Camera &camera, int deltaX, int deltaY){
    glm::vec3 worldUp(0.0f, 1.0f, 0.0f);
    glm::vec3 look = glm::normalize(glm::vec3(camera.scd.look));
    glm::vec3 up   = glm::normalize(glm::vec3(camera.scd.up));
    glm::vec3 right = glm::normalize(glm::cross(look, up));

    float sensitivity = 0.003f; // necessary to keep the rotation from freakingwwwwwwwwsssswzaqZZxZxZwwwwwwaz out
    // to any TAs reading this I accidentally keysmashed while debugging on that last comment but I'm leaving it in because it's funny
    sensitivity = 0.004f;

    float yaw = -deltaX * sensitivity;
    float pitch = -deltaY * sensitivity;

    // rotate around (0, 1, 0) axis
    look = rotateVector(look, worldUp, yaw);

    // rotate around right axis (with clamps to avoid gimbal lock)
    float currentPitch = std::asin(glm::clamp(look.y, -1.0f, 1.0f));
    float maxPitch = glm::radians(89.0f);
    float clampedPitch = glm::clamp(currentPitch + pitch, -maxPitch, maxPitch);
    float actualPitchDelta = clampedPitch - currentPitch;

    look = rotateVector(look, right, actualPitchDelta);

    camera.scd.look = glm::vec4(glm::normalize(look), 0.0f);
    camera.scd.up   = glm::vec4(worldUp, 0.0f);
    camera.view_matrix = camera.constructViewMatrix();
}
