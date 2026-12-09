#pragma once

// Defined before including GLEW to suppress deprecation messages on macOS
#include "camera.h"
#include "renderer.h"
#ifdef __APPLE__
#define GL_SILENCE_DEPRECATION
#endif
#include <GL/glew.h>
#include <glm/glm.hpp>

#include <QWheelEvent>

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
#include "skeleton.h"
#include "linearskinning.h"
#include "animation.h"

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

    float SCENE_RADIUS = 0.f;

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

    void wheelEvent(QWheelEvent *event) override;

    void initMesh(ScenePrimitive &primitive, const std::vector<GLfloat> &data); // called when new scene is loaded in
    void updateMesh(ScenePrimitive &primitive, const std::vector<GLfloat> &data); // called whenever vbo data needs to update, but number of vbos does not change

    // Tick Related Variables
    int m_timer;                                        // Stores timer which attempts to run ~60 times per second
    QElapsedTimer m_elapsedTimer;                       // Stores timer which keeps track of actual time between frames

    // Input Related Variables
    bool m_mouseDown = false;                           // Stores state of left mouse button
    glm::vec2 m_prev_mouse_pos;                         // Stores mouse position
    std::unordered_map<Qt::Key, bool> m_keyMap;         // Stores whether keys are pressed or not

    bool m_escDown;

    float m_deltaX = 0;
    float m_deltaY = 0;
    float m_zoom = 10.0;

    // Device Correction Variables
    double m_devicePixelRatio;

    // ================== MIPMAGE: skeleton, skinning and walking

    // SKELETON data
    Skeleton m_skeleton;

    // LINEAR SKINNING DATA:
    GLuint m_skin_vbo;    GLuint m_skin_vao;    int m_skin_count = 0;
    GLuint m_skin_texture = 0;                          // the character's image on the gpu

    GLuint m_skin_shader;                               // the character's own shader program (skin.vert + skin.frag)

    void uploadSkinData(const std::vector<SkinVertex>& data);

    // CHARACTER (a rigged mesh loaded from a .skin file)
    void loadCharacter(const std::string &path);

    // remembers if a key was down last frame, so i can tell a new press from a held key
    std::unordered_map<Qt::Key, bool> m_keyWasDown;
    bool keyTapped(Qt::Key key);

    // WALKING (the arrow keys move the character around and play its animation)
    std::vector<Animation> m_animations;       // the animations that came in the .skin file, i use the first one
    glm::vec3 m_characterPos = glm::vec3(0.0f);  // where the character stands
    float m_characterAngle = 0.0f;      // which way it faces, in radians (0 = facing +z)
    float m_walkFrame = 0.0f;           // how far into the animation i am, counted in frames
    float m_walkAmount = 0.0f;          // 0 = standing in the idle pose, 1 = fully walking
    int m_loopStart = 0;                // the frame where the first step is fully out, the walk repeats from here
    float m_playSpeed = 1.0f;           // 1 = as fast as in blender, 0.5 = half as fast
    float m_stepSpeed = 2.0f;    // how far it moves per second when the animation plays at blender speed

    void poseCharacter();

    // CASTING (P plays the cast animation once, it is the second animation in the .skin file)
    bool m_casting = false;             // true while the cast is playing
    float m_castFrame = 0.0f;           // how far into the cast i am, counted in frames

    const int STRIDE_SIZE = 14;

    // BLOOM (the bright parts of the picture get a glow around them)
    GLuint m_bright_shader;                             // keeps only the bright parts of a picture
    GLuint m_blur_shader;                               // blurs a picture sideways or up and down
    GLuint m_combine_shader;                            // adds the blurred glow on top of the scene
    GLuint m_quad_vbo;    GLuint m_quad_vao;            // a rectangle that covers the whole screen
    GLuint m_scene_fbo;   GLuint m_scene_texture;       // the scene gets drawn into this texture instead of the screen
    GLuint m_scene_depth;                               // depth for the scene framebuffer, so closer things still cover farther things
    GLuint m_blur_fbo[2]; GLuint m_blur_texture[2];     // two smaller textures the blur bounces between
    int m_bloomShrink = 4;                              // the blur textures are this many times smaller than the window
    bool m_bloomOn = true;
    float m_bloomThreshold = 0.8f;                      // how bright a pixel has to be to glow
    int m_bloomBlurPasses = 5;                          // how many times i blur sideways and then up and down
    float m_bloomStrength = 1.0f;                       // how much of the glow gets added back
    int m_bloomShow = 0;
    // 0 = final picture, 1 = bright parts only, 2 = blurred glow only
    void buildFrameBuffers();
    void sizeFrameBuffers();
    void drawFrame(GLuint screenFBO);

    // DEPTH TESTING
    GLuint m_depthTexture;
};
