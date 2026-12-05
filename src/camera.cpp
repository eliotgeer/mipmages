#include "camera.h"

Camera::Camera() {
}

glm::mat4 Camera::constructViewMatrix(){
    glm::vec3 look = this->scd.look;
    glm::vec3 up = this->scd.up;
    glm::vec4 pos = this->scd.pos;

    glm::vec4 v_1(1, 0, 0, 0);
    glm::vec4 v_2(0, 1, 0, 0);
    glm::vec4 v_3(0, 0, 1, 0);
    glm::vec4 v_4(-pos.x, -pos.y, -pos.z, 1);

    glm::mat4 t(v_1, v_2, v_3, v_4);

    glm::vec3 w = -look/length(look);
    glm::vec3 v = (up - (dot(up, w))*w)/length(up - (dot(up, w))*w);
    glm::vec3 u = cross(v, w);


    glm::vec4 rx(u.x, v.x, w.x, 0);
    glm::vec4 ry(u.y, v.y, w.y, 0);
    glm::vec4 rz(u.z, v.z, w.z, 0);
    glm::vec4 rw(0, 0, 0, 1);
    glm::mat4 r(rx, ry, rz, rw);

    return r*t;
}

glm::mat4 Camera::constructProjectionMatrix(float near, float far, int width, int height){
    float aspect_ratio = static_cast<float>(width) / static_cast<float>(height);
    float widthAngle = 2 * std::atan(aspect_ratio*tan(scd.heightAngle/2));

    // scale
    glm::vec4 s1(1/(far*std::tan(widthAngle/2)), 0, 0, 0);
    glm::vec4 s2(0, 1/(far*std::tan(scd.heightAngle/2)), 0, 0);
    glm::vec4 s3(0, 0, 1/(far), 0);
    glm::vec4 s4(0, 0, 0, 1);

    glm::mat4 s(s1, s2, s3, s4);
    s = glm::transpose(s); // fix later - I swapped rows and columns :(

    // unhinge
    float c = -(near/far);

    glm::vec4 u1(1, 0, 0, 0);
    glm::vec4 u2(0, 1, 0, 0);
    glm::vec4 u3(0, 0, 1/(1+c), -c/(1+c));
    glm::vec4 u4(0, 0, -1, 0);
    glm::mat4 u(u1, u2, u3, u4);
    u = glm::transpose(u);

    // remap to fit OpenGL's coordinates
    glm::vec4 r1(1, 0, 0, 0);
    glm::vec4 r2(0, 1, 0, 0);
    glm::vec4 r3(0, 0, -2, -1);
    glm::vec4 r4(0, 0, 0, 1);
    glm::mat4 r(r1, r2, r3, r4);
    r = glm::transpose(r);

    return r*u*s;
}

// update everything (for a new scene)
void Camera::updateSceneCamera(SceneCameraData new_scd, float near, float far, int width, int height){
    // update scd
    this->scd = new_scd;

    // create new view matrix
    this->view_matrix = this->constructViewMatrix();

    // create new projection matrix
    this->projection_matrix = this->constructProjectionMatrix(near, far, width, height);
}

// update just the parameters (for camera movement/window resizing)
void Camera::updateCameraParams(float near, float far, int width, int height){
    this->projection_matrix = this->constructProjectionMatrix(near, far, width, height);
}

void Camera::translate(const glm::vec3 &deltaWorld) {
    this->scd.pos += glm::vec4(deltaWorld, 0.0f);
    this->view_matrix = this->constructViewMatrix();
}

void Camera::rotate(const glm::vec3 &deltaWorld){

}