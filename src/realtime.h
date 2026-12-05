#pragma once

// Defined before including GLEW to suppress deprecation messages on macOS
#include "camera.h"
#include "renderer.h"
#ifdef __APPLE__
#define GL_SILENCE_DEPRECATION
#endif
#include <GL/glew.h>
#include <glm/glm.hpp>

#include <unordered_map>
#include <QElapsedTimer>
#include <QOpenGLWidget>
#include <QTime>
#include <QTimer>
#include "utils/shaderloader.h"
#include "utils/shapes/Cube.h"
#include "utils/sceneparser.h"
#include "bufhandler.h"
#include "keyhandler.h"

class Realtime : public QOpenGLWidget
{
public:
    Realtime(QWidget *parent = nullptr);
    void finish();                                      // Called on program exit
    void sceneChanged();
    void settingsChanged();
    void saveViewportImage(std::string filePath);

    // Render Data (global object)
    RenderData renderData;
    BufHandler bufHandler;
    Camera camera;

    Renderer m_renderer;

    // ids
    GLuint m_shader; // Stores id of shader program
    GLuint m_portalShader; // Stores id of portal shader program

    GLuint m_fbo; // stores id of fbo

    // seconds since start (used for scrolling textures)
    float m_time = 0.0f;

public slots:
    void tick(QTimerEvent* event);                      // Called once per tick of m_timer

protected:
    void initializeGL() override;                       // Called once at the start of the program
    void paintGL() override;                            // Called whenever the OpenGL context changes or by an update() request
    void resizeGL(int width, int height) override;      // Called when window size changes

private:
    void keyPressEvent(QKeyEvent *event) override;
    void keyReleaseEvent(QKeyEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void timerEvent(QTimerEvent *event) override;

    void initMesh(ScenePrimitive &primitive, const std::vector<GLfloat> &data); // called when new scene is loaded in
    void updateMesh(ScenePrimitive &primitive, const std::vector<GLfloat> &data); // called whenever vbo data needs to update, but number of vbos does not change

    // Tick Related Variables
    int m_timer;                                        // Stores timer which attempts to run ~60 times per second
    QElapsedTimer m_elapsedTimer;                       // Stores timer which keeps track of actual time between frames

    // Input Related Variables
    bool m_mouseDown = false;                           // Stores state of left mouse button
    glm::vec2 m_prev_mouse_pos;                         // Stores mouse position
    std::unordered_map<Qt::Key, bool> m_keyMap;         // Stores whether keys are pressed or not

    // Device Correction Variables
    double m_devicePixelRatio;
};
