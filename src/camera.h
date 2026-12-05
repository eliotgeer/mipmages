#ifndef CAMERA_H
#define CAMERA_H

#include "utils/scenedata.h"
class Camera
{
public:
    Camera();

    SceneCameraData scd;
    glm::mat4 view_matrix;
    glm::mat4 projection_matrix;

    glm::mat4 constructViewMatrix();
    glm::mat4 constructProjectionMatrix(float near, float far, int width, int height);

    void updateSceneCamera(SceneCameraData scd, float near, float far, int width, int height);
    void updateCameraParams(float near, float far, int width, int height);

    // moving camera
    void translate(const glm::vec3 &deltaWorld);
    void rotate(const glm::vec3 &deltaWorld);
};

#endif // CAMERA_H
