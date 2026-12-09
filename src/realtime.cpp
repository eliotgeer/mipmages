#include "realtime.h"

#include <QCoreApplication>
#include <QMouseEvent>
#include <QKeyEvent>
#include <iostream>
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numbers>
#include "glm/gtx/transform.hpp"
#include "mipmage_scene.h"
#include "settings.h"
#include "utils/portal.h"

// ================== Rendering the Scene!

Realtime::Realtime(QWidget *parent)
    : QOpenGLWidget(parent)
{
    m_prev_mouse_pos = glm::vec2(size().width()/2, size().height()/2);
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);

    m_keyMap[Qt::Key_W]       = false;
    m_keyMap[Qt::Key_A]       = false;
    m_keyMap[Qt::Key_S]       = false;
    m_keyMap[Qt::Key_D]       = false;
    m_keyMap[Qt::Key_Control] = false;
    m_keyMap[Qt::Key_Space]   = false;

    // If you must use this function, do not edit anything above this
    this->bufHandler = *new BufHandler();
    this->camera = *new Camera();
}

void Realtime::finish() {
    killTimer(m_timer);
    this->makeCurrent();

    // Students: anything requiring OpenGL calls when the program exits should be done here
    for (RenderShapeData &shape : renderData.shapes){
        glDeleteBuffers(1, &shape.primitive.vbo);
        glDeleteBuffers(1, &shape.primitive.instanceVBO);
        glDeleteVertexArrays(1, &shape.primitive.vao);
    }
    for (RenderShapeData &portal : renderData.portals){
        glDeleteBuffers(1, &portal.primitive.vbo);
        glDeleteVertexArrays(1, &portal.primitive.vao);
        for (FBOHandler &target : portal.primitive.portal.targets) target.destroyFBO();
    }

    this->renderData.shapes.clear();
    this->renderData.portals.clear();

    this->renderData.vbo_cashe.clear();

    for (auto &[path, texID] : this->renderData.texture_cache) {
        if (texID != 0) glDeleteTextures(1, &texID);
    }
    this->renderData.texture_cache.clear();

    m_renderer.cleanup();

    glDeleteProgram(m_shader);
    glDeleteProgram(m_portalShader);

    // the skinned character's mesh and its texture
    glDeleteBuffers(1, &m_skin_vbo);
    glDeleteVertexArrays(1, &m_skin_vao);
    glDeleteTextures(1, &m_skin_texture);
    glDeleteProgram(m_skin_shader);

    // everything the bloom made
    glDeleteProgram(m_bright_shader);
    glDeleteProgram(m_blur_shader);
    glDeleteProgram(m_combine_shader);
    glDeleteBuffers(1, &m_quad_vbo);
    glDeleteVertexArrays(1, &m_quad_vao);
    glDeleteFramebuffers(1, &m_scene_fbo);
    glDeleteTextures(1, &m_scene_texture);
    // glDeleteRenderbuffers(1, &m_scene_depth);
    glDeleteFramebuffers(2, m_blur_fbo);
    glDeleteTextures(2, m_blur_texture);

    this->doneCurrent();
}

void Realtime::initializeGL() {
    m_devicePixelRatio = this->devicePixelRatio();

    m_timer = startTimer(1000/60);
    m_elapsedTimer.start();

    // Initializing GL.
    // GLEW (GL Extension Wrangler) provides access to OpenGL functions.
    glewExperimental = GL_TRUE;
    GLenum err = glewInit();
    if (err != GLEW_OK) {
        std::cerr << "Error while initializing GL: " << glewGetErrorString(err) << std::endl;
    }
    std::cout << "Initialized GL: Version " << glewGetString(GLEW_VERSION) << std::endl;

    // Allows OpenGL to draw objects appropriately on top of one another
    glEnable(GL_DEPTH_TEST);
    // Tells OpenGL to only draw the front face
    glEnable(GL_CULL_FACE);
    // Tells OpenGL how big the screen is
    glViewport(0, 0, size().width() * m_devicePixelRatio, size().height() * m_devicePixelRatio);

    // Students: anything requiring OpenGL calls when the program starts should be done here
    // Task 4: Set the clear color here
    glClearColor(0, 0, 0, 1);

    // Shader setup (DO NOT EDIT)
    m_shader = ShaderLoader::createShaderProgram(":/resources/shaders/default.vert", ":/resources/shaders/default.frag");
    m_portalShader = ShaderLoader::createShaderProgram(":/resources/shaders/portal.vert", ":/resources/shaders/portal.frag");

    // renderer GL resources (placeholder texture)
    m_renderer.init();

    // set up vbo cashe
    this->bufHandler.updateVBOCache(renderData.vbo_cashe, 1, 1);

    // reserve GL ids for the skinned character's mesh (empty until a .skin file is loaded)
    glGenBuffers(1, &m_skin_vbo);    glGenVertexArrays(1, &m_skin_vao);

    m_skin_shader = ShaderLoader::createShaderProgram(":/resources/shaders/skin.vert", ":/resources/shaders/skin.frag");

    // BLOOM: everything bloom needs: 3 small shaders, a full screen rectangle and 3 framebuffers
    // (this has to stay above the scene line, after it OpenGL is switched off until the first paint)
    buildFrameBuffers();

    // CREATE MIPMAGE SCENE
    MipmageScene scene = MipmageScene(this);
    // the skinned character has its own shaders
    // m_skin_shader = ShaderLoader::createShaderProgram(":/resources/shaders/skin.vert", ":/resources/shaders/skin.frag");
}

// called when new scene is loaded in
void Realtime::initMesh(ScenePrimitive &primitive, const std::vector<GLfloat> &data){
    // primitive.numVertices = data.size() / 8; // Change 6 to 8 for uvs
    primitive.numVertices = data.size() / STRIDE_SIZE; // 14 FOR TANGENT BITANGENT
    // ================== Vertex Buffer Objects

    // generate/bind vbo
    glGenBuffers(1, &primitive.vbo);
    glBindBuffer(GL_ARRAY_BUFFER, primitive.vbo);

    // upload data
    glBufferData(GL_ARRAY_BUFFER, sizeof(GLfloat) * data.size(), data.data(), GL_STATIC_DRAW);

    // ================== Vertex Array Objects

    // generate/bind vao
    glGenVertexArrays(1, &primitive.vao);
    glBindVertexArray(primitive.vao);

    // GLsizei stride = 8*sizeof(GLfloat);
    GLsizei stride = STRIDE_SIZE*sizeof(GLfloat);

    //position
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, 0);

    //normals
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void*>(3 * sizeof(GLfloat)));

    //uvs
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void*>(6 * sizeof(GLfloat)));

    // TANGENTS
    glEnableVertexAttribArray(3);
    glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void*>(8 * sizeof(GLfloat)));

    // BITANGENTS
    glEnableVertexAttribArray(4);
    glVertexAttribPointer(4, 3, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void*>(11 * sizeof(GLfloat)));

    // ================== INSTANCE VBO SETUP
    int amount = primitive.instancer.amount;
    // std::cout << amount << std::endl;
    srand(time(nullptr));
    if (primitive.modelMatrices.empty()) { // RANDOMIZES ON FIRST VBO GENERATION ONLY
        switch(primitive.instancer.type) {
        case SceneInstancer::InstancerType::SINGLE_INSTANCE: { // REGULAR SINGLE VBO
            primitive.modelMatrices.push_back(glm::mat4{1.f});
            glGenBuffers(1, &primitive.instanceVBO);
            glBindBuffer(GL_ARRAY_BUFFER, primitive.instanceVBO);
            glBufferData(GL_ARRAY_BUFFER, primitive.modelMatrices.size() * sizeof(glm::mat4), primitive.modelMatrices.data(), GL_STATIC_DRAW);
            break;
        }
        case SceneInstancer::InstancerType::RADIAL_INSTANCE: { // RADIAL VBO
            float radius = primitive.instancer.radius;
            glm::vec3 transform_offset = primitive.instancer.offset;
            glm::vec3 scale_variation = primitive.instancer.scale_variation;
            glm::vec3 rotation_variation = primitive.instancer.rotation_variation;
            float randomness = primitive.instancer.randomness;
            auto rand0to1 = [randomness]() -> float{
                return (float) rand() / (float) RAND_MAX * randomness;
            };
            auto randNeg1to1 = [randomness, rand0to1]() -> float{
                return ((rand() / (float) RAND_MAX) * 2.f - 1) * randomness;
            };
            for (unsigned int i = 0; i < amount; i++)
            {
                glm::mat4 model = glm::mat4(1.0f);
                float angle = glm::radians((float)i / (float)amount * 360.0f);
                float x = sin(angle) * radius + randNeg1to1() * transform_offset.x;
                float y = randNeg1to1() * transform_offset.y;
                float z = cos(angle) * radius + randNeg1to1() * transform_offset.z;
                model = glm::translate(model, glm::vec3(x, y, z));
                // float scale = 1.f + 1.f * scale_variation * randNeg1to1();
                float xScale = 1.f + 1.f * scale_variation.x * rand0to1();
                float yScale = 1.f + 1.f * scale_variation.y * rand0to1();
                float zScale = 1.f + 1.f * scale_variation.z * rand0to1();
                model = glm::scale(model, glm::vec3(xScale, yScale, zScale));
                float xAngle = randNeg1to1() * rotation_variation.x * (2 * std::numbers::pi);
                float yAngle = randNeg1to1() * rotation_variation.y * (2 * std::numbers::pi);
                float zAngle = randNeg1to1() * rotation_variation.z * (2 * std::numbers::pi);
                model = glm::rotate(model, xAngle, glm::vec3(1.f, 0.f, 0.f)); // ROTATE X
                model = glm::rotate(model, yAngle, glm::vec3(0.f, 1.f, 0.f)); // ROTATE Y
                model = glm::rotate(model, zAngle, glm::vec3(0.f, 0.f, 1.f)); // ROTATE Z
                primitive.modelMatrices.push_back(model);
            }

            glGenBuffers(1, &primitive.instanceVBO);
            glBindBuffer(GL_ARRAY_BUFFER, primitive.instanceVBO);
            glBufferData(GL_ARRAY_BUFFER, primitive.modelMatrices.size() * sizeof(glm::mat4), primitive.modelMatrices.data(), GL_STATIC_DRAW);

            break;
        }
        }

        // INSTANCING PARAMETERS
        glBindBuffer(GL_ARRAY_BUFFER, primitive.instanceVBO);
        glEnableVertexAttribArray(5);
        glVertexAttribPointer(5, 4, GL_FLOAT, GL_FALSE, sizeof(glm::mat4), reinterpret_cast<void*>(0));
        glVertexAttribDivisor(5, 1);
        glEnableVertexAttribArray(6);
        glVertexAttribPointer(6, 4, GL_FLOAT, GL_FALSE, sizeof(glm::mat4), reinterpret_cast<void*>(1 * sizeof(glm::vec4)));
        glVertexAttribDivisor(6, 1);
        glEnableVertexAttribArray(7);
        glVertexAttribPointer(7, 4, GL_FLOAT, GL_FALSE, sizeof(glm::mat4), reinterpret_cast<void*>(2 * sizeof(glm::vec4)));
        glVertexAttribDivisor(7, 1);
        glEnableVertexAttribArray(8);
        glVertexAttribPointer(8, 4, GL_FLOAT, GL_FALSE, sizeof(glm::mat4), reinterpret_cast<void*>(3 * sizeof(glm::vec4)));
        glVertexAttribDivisor(8, 1);
    }

    // ================== Returning to Default State
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}

// called whenever vbo data needs to update, but number of vbos does not change
void Realtime::updateMesh(ScenePrimitive &primitive, const std::vector<GLfloat> &data){
    // primitive.numVertices = data.size() / 8;
    primitive.numVertices = data.size() / STRIDE_SIZE; // 14 FOR TANGENT BITANGENT

    glBindBuffer(GL_ARRAY_BUFFER, primitive.vbo); // Task 6
    glBufferData(GL_ARRAY_BUFFER, sizeof(GLfloat) * data.size(), data.data(), GL_STATIC_DRAW); // Task 9
    glBindBuffer(GL_ARRAY_BUFFER, 0); // Task 14
}

void Realtime::paintGL() {

    // FOG BG
    glClearColor(settings.m_bgColor.r, settings.m_bgColor.g, settings.m_bgColor.b, 1.f); // SETS BACKGROUND COLOR

    // Students: anything requiring OpenGL calls every frame should be done here
    glm::vec2 screenSize(size().width() * m_devicePixelRatio, size().height() * m_devicePixelRatio);

    GLint screenFBO = 0;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &screenFBO);

    // the skinned character for this frame: its mesh, its texture and one skin matrix per joint
    // it is handed to every renderScene call so it gets drawn in every pass
    SkinnedCharacter character;
    character.shader = m_skin_shader;
    character.vao = m_skin_vao;
    character.vertexCount = m_skin_count;
    character.texture = m_skin_texture;
    character.skinMatrices = m_skeleton.skinMatrices();



    // 1. render what you see through each portal into that portal's FBO.
    for (const RenderShapeData &portal : renderData.portals){
        // get pointer to entrance portal and the one linked to it
        const ScenePortal &enter = portal.primitive.portal;
        const RenderShapeData *linked = Portal::findById(renderData.portals, enter.linkedTo);

        // catching an unlinked portal: one level from the player's view, unclipped (acts like a window)
        if (!linked) {
            m_renderer.renderScene(renderData, m_shader, camera.view_matrix, camera.projection_matrix,
                                   glm::vec4(0.0f), enter.targets[0].m_fbo, screenSize, m_time, &character);
            continue;
        }
        const ScenePortal &exit = linked->primitive.portal;
        // set by the "Portal Depth" slider; each level is one extra scene render per portal
        const int depth = std::max(1, settings.portalDepth);

        // view matrices for each level (level 0 is just the player view)
        std::vector<glm::mat4> levelViews = Portal::levelViews(camera.view_matrix, enter, exit, depth);

        // every level comes out of the exit portal, so the same clip plane applies to all of them
        glm::vec4 clipPlane = Portal::clipPlane(exit);

        // portal recursion
        // steps:
        // 1. render the base scene
        // 2. renders the deepest level of portals (no sampleTarget, renders as a flat color)
        // 3. render the scene again, this time with the previous level of portals visible
        // 4. render the next level of portals and so on and so forth
        for (int i = depth; i >= 1; i--) {
            // writeTarget pingpongs back and forth between the portals
            int writeTarget  = (i + 1) % 2;
            int sampleTarget = (i < depth) ? i % 2 : -1;

            // render scene
            m_renderer.renderScene(renderData, m_shader, levelViews[i], camera.projection_matrix,
                                   clipPlane, enter.targets[writeTarget].m_fbo, screenSize, m_time, &character);
            // render portals
            m_renderer.renderPortals(renderData, m_portalShader, screenSize,
                                     levelViews[i], camera.projection_matrix,
                                     m_time, clipPlane, &enter, sampleTarget);
        }
    }

    // BLOOM: with bloom on, the main view goes into my own texture instead of the screen,
    // so i can work on it before it gets shown
    GLuint mainTarget = m_bloomOn ? m_scene_fbo : static_cast<GLuint>(screenFBO);

    // 2. render the main view to the screen
    m_renderer.renderScene(renderData, m_shader, camera.view_matrix, camera.projection_matrix,
                           glm::vec4(0), mainTarget, screenSize, m_time, &character);

    // 3. draw portals on top, each sampling its own FBO (renderScene clears the screen, so this goes last)
    m_renderer.renderPortals(renderData, m_portalShader, screenSize, camera.view_matrix, camera.projection_matrix, m_time);

    // BLOOM: the scene and its portals are in my texture now, so add the glow and put the result on the screen
    if (m_bloomOn) drawFrame(screenFBO);
}

void Realtime::resizeGL(int w, int h) {
    this->makeCurrent();
    // Tells OpenGL how big the screen is
    glViewport(0, 0, size().width() * m_devicePixelRatio, size().height() * m_devicePixelRatio);

    // Students: anything requiring OpenGL calls when the program starts should be done here
    this->camera.updateCameraParams(settings.nearPlane, settings.farPlane,
                                    size().width() * m_devicePixelRatio, size().height() * m_devicePixelRatio);

    // portal FBOs must match the screen so screen-space sampling lines up
    for (RenderShapeData &portal : renderData.portals){
        for (FBOHandler &target : portal.primitive.portal.targets){
            target.resizeFBO(size().width() * m_devicePixelRatio, size().height() * m_devicePixelRatio);
        }
    }

    // BLOOM: the bloom textures have to be the same size as the window
    sizeFrameBuffers();

    this->doneCurrent();
}

void Realtime::sceneChanged() {
    this->makeCurrent();

    // a .skin file is a character, not a scene, so it goes to my character loader instead of the scene parser
    std::string chosen = settings.sceneFilePath;
    std::cout << chosen << std::endl;
    if (chosen.size() >= 5 && chosen.substr(chosen.size() - 5) == ".skin") {
        loadCharacter(chosen);
        update();
        this->doneCurrent();
        return;
    }

    for (RenderShapeData &shape : renderData.shapes){
        glDeleteBuffers(1, &shape.primitive.vbo);
        glDeleteVertexArrays(1, &shape.primitive.vao);
    }
    for (RenderShapeData &portal : renderData.portals){
        glDeleteBuffers(1, &portal.primitive.vbo);
        glDeleteVertexArrays(1, &portal.primitive.vao);
        for (FBOHandler &target : portal.primitive.portal.targets) target.destroyFBO();
    }

    renderData.lights.clear();
    renderData.shapes.clear();
    renderData.portals.clear();

    // parse new scene
    if (!SceneParser::parse(settings.sceneFilePath, renderData)){
        std::cout << "failed to parse file" << std::endl;
    }

    this->camera.updateSceneCamera(renderData.cameraData, settings.nearPlane, settings.farPlane,
                                   size().width() * m_devicePixelRatio, size().height() * m_devicePixelRatio);

    this->bufHandler.updateVBOCache(renderData.vbo_cashe, settings.shapeParameter1, settings.shapeParameter2);

    for (RenderShapeData &shape : renderData.shapes){
        initMesh(shape.primitive, renderData.vbo_cashe[this->bufHandler.getMeshName(shape.primitive)]);
    }
    for (RenderShapeData &portal : renderData.portals){
        initMesh(portal.primitive, renderData.vbo_cashe[this->bufHandler.getMeshName(portal.primitive)]);
        // only these copies (in renderData.portals) own GL ids for the portal's FBOs.
        // two targets per portal: recursion levels ping-pong between them so a level never
        // samples the texture it's rendering into
        for (FBOHandler &target : portal.primitive.portal.targets){
            target.makeFBO(size().width() * m_devicePixelRatio, size().height() * m_devicePixelRatio);
        }
    }

    update(); // asks for a PaintGL() call to occur
    this->doneCurrent();
}


// ------------------- buildBloomBuffers (makes the shaders, the full screen rectangle and the framebuffers, once)

void Realtime::buildFrameBuffers() {
    // all 3 use the same tiny vertex shader, only the fragment shader is different
    m_bright_shader = ShaderLoader::createShaderProgram(
        ":/resources/shaders/bloom.vert",
        ":/resources/shaders/bright.frag"
        );
    m_blur_shader = ShaderLoader::createShaderProgram(
        ":/resources/shaders/bloom.vert",
        ":/resources/shaders/blur.frag"
        );
    m_combine_shader = ShaderLoader::createShaderProgram(
        ":/resources/shaders/bloom.vert",
        ":/resources/shaders/combine.frag"
        );

    // a rectangle made of 2 triangles that covers the whole screen
    // 2 floats per corner (x and y), the screen goes from -1 to 1 both ways
    std::vector<float> corners = {
        -1.0f, -1.0f,    1.0f, -1.0f,    1.0f,  1.0f,
        -1.0f, -1.0f,    1.0f,  1.0f,   -1.0f,  1.0f
    };

    glGenBuffers(1, &m_quad_vbo);
    glGenVertexArrays(1, &m_quad_vao);

    glBindBuffer(GL_ARRAY_BUFFER, m_quad_vbo);
    glBufferData(GL_ARRAY_BUFFER,
                 corners.size() * sizeof(float),
                 corners.data(),
                 GL_STATIC_DRAW);

    glBindVertexArray(m_quad_vao);

    // attribute 0 = corner (2 floats)
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE,
                          2 * sizeof(float),
                          reinterpret_cast<void*>(0));

    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    // reserve GL ids: 1 framebuffer for the scene, 2 for the blur
    glGenFramebuffers(1, &m_scene_fbo);
    glGenTextures(1, &m_scene_texture);
    // glGenRenderbuffers(1, &m_scene_depth);
    glGenFramebuffers(2, m_blur_fbo);
    glGenTextures(2, m_blur_texture);

    // DEPTH TEXTURE
    glGenTextures(1, &m_depthTexture);

    // give the textures their size
    sizeFrameBuffers();

    // remember which framebuffer was in use so i can put it back at the end
    GLint before = 0;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &before);

    // scene framebuffer = a color texture to draw into + depth
    glBindFramebuffer(GL_FRAMEBUFFER, m_scene_fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, m_scene_texture, 0);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, m_depthTexture, 0); // BIND DEPTH TEXTURE
    // glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, m_scene_depth);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        std::cerr << "bloom: the scene framebuffer is not complete" << std::endl;
    }

    // blur framebuffers = only a color texture each, a flat picture needs no depth
    for (int i = 0; i < 2; i++) {
        glBindFramebuffer(GL_FRAMEBUFFER, m_blur_fbo[i]);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, m_blur_texture[i], 0);
        if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
            std::cerr << "bloom: a blur framebuffer is not complete" << std::endl;
        }
    }

    glBindFramebuffer(GL_FRAMEBUFFER, before);
}

// ------------------- sizeBloomBuffers (gives the bloom textures the size of the window, again every time it changes)

void Realtime::sizeFrameBuffers() {
    // the window size in real pixels (a mac retina screen has 2 pixels per point)
    int w = std::max(1, (int)(size().width() * m_devicePixelRatio));
    int h = std::max(1, (int)(size().height() * m_devicePixelRatio));

    // scene texture: same size as the window
    // 16F means every color is stored as a float, so nothing gets rounded off while i blur
    glBindTexture(GL_TEXTURE_2D, m_scene_texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, w, h, 0, GL_RGBA, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    // depth for the scene, same size
    // glBindRenderbuffer(GL_RENDERBUFFER, m_scene_depth);
    // glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, w, h);
    // glBindRenderbuffer(GL_RENDERBUFFER, 0);

    // DEPTH TESTING
    // glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D, m_depthTexture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, w, h, 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    // blur textures: smaller than the window
    // the same blur then reaches further on screen, and there are fewer pixels to blur
    int smallW = std::max(1, w / m_bloomShrink);
    int smallH = std::max(1, h / m_bloomShrink);
    for (int i = 0; i < 2; i++) {
        glBindTexture(GL_TEXTURE_2D, m_blur_texture[i]);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, smallW, smallH, 0, GL_RGBA, GL_FLOAT, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        // clamp = at the edge of the picture, repeat the edge pixel instead of wrapping around to the other side
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    }

    glBindTexture(GL_TEXTURE_2D, 0);
    // glBindTexture(GL_TEXTURE_2D, 2); // DEPTH
}

// ------------------- drawBloom (bright parts -> blur -> add on top of the scene -> screen)

void Realtime::drawFrame(GLuint screenFBO) {
    // remember the size i was drawing at, the blur steps draw smaller
    GLint viewport[4];
    glGetIntegerv(GL_VIEWPORT, viewport);

    // these are flat pictures, there is no closer or farther
    glDisable(GL_DEPTH_TEST);

    glBindVertexArray(m_quad_vao);
    glActiveTexture(GL_TEXTURE0);
    glViewport(0, 0, std::max(1, viewport[2] / m_bloomShrink), std::max(1, viewport[3] / m_bloomShrink));

    // ---- step 1: keep only the bright parts of the scene (scene texture -> blur texture 0)
    glBindFramebuffer(GL_FRAMEBUFFER, m_blur_fbo[0]);
    glUseProgram(m_bright_shader);
    glUniform1i(glGetUniformLocation(m_bright_shader, "image"), 0);
    glUniform1f(glGetUniformLocation(m_bright_shader, "threshold"), m_bloomThreshold);
    glBindTexture(GL_TEXTURE_2D, m_scene_texture);
    glDrawArrays(GL_TRIANGLES, 0, 6);

    // ---- step 2: blur it, sideways then up and down, over and over
    // i can not read a texture and draw into it at the same time,
    // so it bounces: read 0 draw into 1, read 1 draw into 0, and so on
    int from = 0;
    int blurDraws = (m_bloomShow == 1) ? 0 : m_bloomBlurPasses * 2; // looking at the bright parts only = no blur
    glUseProgram(m_blur_shader);
    glUniform1i(glGetUniformLocation(m_blur_shader, "image"), 0);
    for (int i = 0; i < blurDraws; i++) {
        int to = 1 - from;
        glBindFramebuffer(GL_FRAMEBUFFER, m_blur_fbo[to]);
        glUniform1i(glGetUniformLocation(m_blur_shader, "horizontal"), (i % 2 == 0) ? 1 : 0);
        glBindTexture(GL_TEXTURE_2D, m_blur_texture[from]);
        glDrawArrays(GL_TRIANGLES, 0, 6);
        from = to;
    }

    // ---- step 3: scene + glow, drawn to where the picture was supposed to go, at full size again
    glBindFramebuffer(GL_FRAMEBUFFER, screenFBO);
    glViewport(viewport[0], viewport[1], viewport[2], viewport[3]);
    glUseProgram(m_combine_shader);
    glUniform1i(glGetUniformLocation(m_combine_shader, "scene"), 0);
    glUniform1i(glGetUniformLocation(m_combine_shader, "glow"), 1);
    glUniform1f(glGetUniformLocation(m_combine_shader, "strength"), m_bloomStrength);
    glUniform1i(glGetUniformLocation(m_combine_shader, "show"), m_bloomShow);

    // DEPTH UNIFORMS
    glUniform1f(glGetUniformLocation(m_combine_shader, "near"), settings.nearPlane);
    glUniform1f(glGetUniformLocation(m_combine_shader, "far"), settings.farPlane);
    glUniform1f(glGetUniformLocation(m_combine_shader, "fog_density"), settings.m_fogColor[3]);
    glUniform3fv(glGetUniformLocation(m_combine_shader, "fog_color"), 1, &settings.m_fogColor[0]);

    // FEATURES
    glUniform1i(glGetUniformLocation(m_combine_shader, "bloomEnabled"), settings.m_bloomEnabled);
    glUniform1i(glGetUniformLocation(m_combine_shader, "fogEnabled"), settings.m_fogEnabled);

    // texture slot 0 = the scene, texture slot 1 = whichever blur texture was drawn into last
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, m_scene_texture);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, m_blur_texture[from]);

    // TEXTURE SLOT 2 = DEPTH TEXTURE
    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D, m_depthTexture);
    glUniform1i(glGetUniformLocation(m_combine_shader, "depthTexture"), 2);

    // DRAW
    glDrawArrays(GL_TRIANGLES, 0, 6);

    // put everything back how the rest of my code expects it
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, 0);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, 0);
    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D, 0);

    glBindVertexArray(0);
    glUseProgram(0);
    glEnable(GL_DEPTH_TEST);
}

void Realtime::settingsChanged() {
    this->makeCurrent();

    this->camera.updateCameraParams(settings.nearPlane, settings.farPlane,
                                    size().width() * m_devicePixelRatio, size().height() * m_devicePixelRatio);

    this->bufHandler.updateVBOCache(renderData.vbo_cashe, settings.shapeParameter1, settings.shapeParameter2);

    for (RenderShapeData &shape : renderData.shapes){
        updateMesh(shape.primitive, renderData.vbo_cashe[this->bufHandler.getMeshName(shape.primitive)]);
    }
    for (RenderShapeData &portal : renderData.portals){
        updateMesh(portal.primitive, renderData.vbo_cashe[this->bufHandler.getMeshName(portal.primitive)]);
    }

    update(); // asks for a PaintGL() call to occur
    this->doneCurrent();
}

// ================== MIPMAGE: skeleton, skinning and walking

// ------------------ loadCharacter (loads a rigged mesh and its skeleton from a .skin file)

void Realtime::loadCharacter(const std::string &path) {
    linearskinning mesh;
    Skeleton skeleton;
    if (!linearskinning::loadFromFile(path, mesh, skeleton)) return;

    // the skeleton from the file is in its rest pose, so this is the pose the skin is attached in
    m_skeleton = skeleton;
    m_skeleton.setBindPose();

    m_skin_count = mesh.vertices.size();
    uploadSkinData(mesh.vertices);

    // throw away the texture of the character that was loaded before,
    // then load the new image the same way the scene's textures get loaded
    glDeleteTextures(1, &m_skin_texture);
    m_skin_texture = SceneParser::loadTexture(mesh.texture);

    // the same file also holds the animation i made in blender
    m_animations.clear();
    Animation::loadFromFile(path, m_animations);

    // start standing at the origin, facing +z, at the start of the animation
    m_characterPos = glm::vec3(0.0f);
    m_characterAngle = 0.0f;
    m_walkFrame = 0.0f;
    m_walkAmount = 0.0f;

    // my clip is idle, then first step, then second step, so the first step is the middle frame
    m_loopStart = (static_cast<int>(m_animations[0].frames.size()) - 1) / 2;

    // put the character in its idle pose (frame 0) instead of the t-pose
    poseCharacter();
}

// ------------------- poseCharacter (works out the pose for right now and puts the skeleton in it)

void Realtime::poseCharacter() {
    const Animation &walk = m_animations[0];
    float last = static_cast<float>(walk.frames.size() - 1);

    // my clip only has frame 0 (idle) -> middle frame (first step) -> last frame (second step)
    // to keep walking it has to go first step, second step, first step, second step...
    // so after the middle frame i play forwards to the last frame, then backwards to the middle, and repeat
    float frame = m_walkFrame;
    float length = last - m_loopStart; // how many frames one step takes
    if (frame > m_loopStart) {
        // how far i am into one trip there and back (0 up to 2 steps)
        float along = std::fmod(frame - m_loopStart, 2.0f * length);
        // on the way back, count down instead of up
        if (along > length) along = 2.0f * length - along;
        frame = m_loopStart + along;
    }

    // mix the idle pose (frame 0) with the walking pose: 0 = all idle, 1 = all walking
    Frame pose = Animation::blend(walk.frames[0], walk.poseAt(frame), m_walkAmount);

    // CASTING: while the cast plays, its pose is used instead
    if (m_casting) {
        const Animation &cast = m_animations[1];
        float castLast = static_cast<float>(cast.frames.size() - 1);

        // my cast ends with his arm up, so i play it forwards and then backwards to bring the arm down again
        float castFrame = m_castFrame;
        if (castFrame > castLast) castFrame = 2.0f * castLast - castFrame;

        pose = cast.poseAt(castFrame);
    }

    // joint 0 is the root and every other joint hangs off it,
    // so moving and turning the root moves and turns the whole character
    glm::quat facing = glm::angleAxis(m_characterAngle, glm::vec3(0.0f, 1.0f, 0.0f));
    pose[0].offset = m_characterPos + facing * pose[0].offset;
    pose[0].rotation = facing * pose[0].rotation;

    Animation::apply(m_skeleton, pose);
}

// -------------------- uploadSkinData (pushes a skinned mesh to GPU and sets its 5 attributes)

void Realtime::uploadSkinData(const std::vector<SkinVertex>& data) {
    glBindBuffer(GL_ARRAY_BUFFER, m_skin_vbo);
    glBufferData(GL_ARRAY_BUFFER,
                 data.size() * sizeof(SkinVertex),
                 data.data(),
                 GL_STATIC_DRAW);

    glBindVertexArray(m_skin_vao);

    // attribute 0 = position (3 floats)
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE,
                          sizeof(SkinVertex),
                          reinterpret_cast<void*>(offsetof(SkinVertex, position)));

    // attribute 1 = normal (3 floats)
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE,
                          sizeof(SkinVertex),
                          reinterpret_cast<void*>(offsetof(SkinVertex, normal)));

    // attribute 2 = uv, where the vertex sits on its texture (2 floats)
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE,
                          sizeof(SkinVertex),
                          reinterpret_cast<void*>(offsetof(SkinVertex, uv)));

    // attribute 3 = weights (4 floats)
    glEnableVertexAttribArray(3);
    glVertexAttribPointer(3, 4, GL_FLOAT, GL_FALSE,
                          sizeof(SkinVertex),
                          reinterpret_cast<void*>(offsetof(SkinVertex, weights)));

    // attribute 4 = joint indices (4 whole numbers, so it needs the I version of the call)
    glEnableVertexAttribArray(4);
    glVertexAttribIPointer(4, 4, GL_INT,
                           sizeof(SkinVertex),
                           reinterpret_cast<void*>(offsetof(SkinVertex, joints)));

    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

// ------------------- keyTapped

// true only on the frame a key goes from up to down, so holding it does not repeat
bool Realtime::keyTapped(Qt::Key key) {
    bool down = m_keyMap[key];
    bool tapped = down && !m_keyWasDown[key];
    m_keyWasDown[key] = down;
    return tapped;
}

// ================== Camera Movement!

void Realtime::keyPressEvent(QKeyEvent *event) {
    m_keyMap[Qt::Key(event->key())] = true;
}

void Realtime::keyReleaseEvent(QKeyEvent *event) {
    m_keyMap[Qt::Key(event->key())] = false;
}

void Realtime::mousePressEvent(QMouseEvent *event) {
    if (event->buttons().testFlag(Qt::LeftButton)) {
        m_mouseDown = true;
        m_prev_mouse_pos = glm::vec2(event->position().x(), event->position().y());
    }
}

void Realtime::mouseReleaseEvent(QMouseEvent *event) {
    if (!event->buttons().testFlag(Qt::LeftButton)) {
        m_mouseDown = false;
    }
}

void Realtime::wheelEvent(QWheelEvent *event) {
    m_zoom -= event->angleDelta().y() / 100.f;
}

void Realtime::mouseMoveEvent(QMouseEvent *event) {
    if (m_mouseDown) {
        int posX = event->position().x();
        int posY = event->position().y();
        int deltaX = posX - m_prev_mouse_pos.x;
        int deltaY = posY - m_prev_mouse_pos.y;
        m_prev_mouse_pos = glm::vec2(posX, posY);

        m_deltaX += deltaX;
        m_deltaY += deltaY;

        // // Use deltaX and deltaY here to rotate
        // if (std::abs(deltaX) > 0 || std::abs(deltaY) > 0){
        //     KeyHandler::updateCameraRot(this->camera, deltaX, deltaY);
        // }

        // update(); // asks for a PaintGL() call to occur
    }
}

void Realtime::timerEvent(QTimerEvent *event) {
    int elapsedms   = m_elapsedTimer.elapsed();
    float deltaTime = elapsedms * 0.001f;
    m_time += deltaTime;
    m_elapsedTimer.restart();

    // // Use deltaTime and m_keyMap here to move around
    // KeyHandler::updateCameraPos(this->camera, m_keyMap, deltaTime);

    // // Use deltaX and deltaY here to rotate
    // if (std::abs(m_deltaX) > 0 || std::abs(m_deltaY) > 0){
    //     KeyHandler::updateCameraRot(this->camera, m_deltaX, m_deltaY);
    //     m_deltaX = 0;
    //     m_deltaY = 0;
    // }

    // CAMERA ORBITING
    glm::vec3 camOrigin = m_characterPos + glm::vec3(0.f, 1.f, 0.f);
    glm::vec3 upVec = glm::vec3(0,1,0);

    m_zoom = glm::clamp(m_zoom, 3.f, 50.f);
    camera.view_matrix = glm::mat4(1);
    glm::mat4 rot = glm::rotate(glm::radians(-1 * m_deltaX),upVec);
    glm::vec3 eye = glm::vec3(m_zoom,0,0);
    eye = glm::vec3(rot * glm::vec4(eye,1));
    glm::vec3 eyeX = eye;

    m_deltaY = glm::clamp(m_deltaY, 10.f, 80.f);
    rot = glm::rotate(glm::radians(-1 * m_deltaY),glm::cross(upVec,eye));
    eye = glm::vec3(rot * glm::vec4(eye,1));

    camera.view_matrix = glm::lookAt(eye,camOrigin,upVec);

    // camera.projection_matrix = glm::perspective(glm::radians(45.0),1.0 * width() / height(), settings.nearPlane, settings.farPlane);
    camera.constructProjectionMatrix(settings.nearPlane, settings.farPlane, glm::radians(45.0), 1.0 * width() / height());


    // BLOOM: G turns it on and off
    if (keyTapped(Qt::Key_G)) m_bloomOn = !m_bloomOn;

    // WALKING: the arrow keys move the character, and its animation plays while one is held
    if (!m_animations.empty()) {
        // add up every direction that has its arrow key held down
        // up arrow = away from the starting camera (-z), right arrow = +x
        glm::vec3 fowardDir = glm::normalize(- eyeX);
        glm::vec3 rightDir = glm::cross(fowardDir, upVec);

        glm::vec3 direction(0.0f);
        if (m_keyMap[Qt::Key_Up])    direction += fowardDir;
        if (m_keyMap[Qt::Key_W])     direction += fowardDir;
        if (m_keyMap[Qt::Key_Down])  direction -= fowardDir;
        if (m_keyMap[Qt::Key_S])     direction -= fowardDir;
        if (m_keyMap[Qt::Key_Right]) direction += rightDir;
        if (m_keyMap[Qt::Key_D])     direction += rightDir;
        if (m_keyMap[Qt::Key_Left])  direction -= rightDir;
        if (m_keyMap[Qt::Key_A])     direction -= rightDir;

        // CASTING: P starts the cast (the second animation in the file), it plays once
        if (m_keyMap[Qt::Key_P] && !m_casting) {
            m_casting = true;
            m_castFrame = 0.0f;

            // spawn a portal
            // which way the wizard faces, flat on the ground (angle 0 = +z, same as poseCharacter)
            glm::vec3 facing(std::sin(m_characterAngle), 0.0f, std::cos(m_characterAngle));

            // TODO: RAYCAST IN CLEARING CIRCLE
            // glm::vec2 originToCenter =  this.center.minus(r.src);
            // double L = originToCenter.dot(r.dir);
            // Vec2d projectionPoint = r.src.plus(r.dir.smult(L));
            glm::vec2 rDir = glm::vec2(facing.x, facing.z);
            glm::vec2 rPos = glm::vec2(m_characterPos.x, m_characterPos.z);
            glm::vec2 originToCenter = - rPos;
            float L = glm::dot(originToCenter, rDir);
            glm::vec2 projPoint = rPos + rDir * L;
            float x = std::sqrt(projPoint.x * projPoint.x + projPoint.y * projPoint.y);
            float castDistance = std::sqrt(SCENE_RADIUS * SCENE_RADIUS - x * x) + L; // SHOOTS TO EDGE OF CLEARING

            // const float castDistance = 2.0f;  // how far in front of the wizard the portal appears
            const float portalWidth  = 1.5f;
            const float portalHeight = 2.5f;

            // in front of the wizard, raised by half its height so the bottom edge sits on his ground level
            // (the quad is centered on its origin)
            glm::vec3 translate = m_characterPos + facing * castDistance + glm::vec3(0.0f, portalHeight / 2.0f, 0.0f);
            // the quad faces +z; turning it by the wizard's angle + 180 degrees makes its front face back toward him
            // float angle = m_characterAngle + glm::pi<float>();
            float angle = atan2(translate.x, translate.z) + glm::pi<float>(); // FACES CENTER OF CLEARING
            glm::vec3 rotate(0.0f, 1.0f, 0.0f);
            // z scale must stay nonzero: makePortal normalizes the local z axis to get the portal normal
            glm::vec3 scale(portalWidth, portalHeight, 1.0f);
            int id;
            (renderData.portals.empty()) ? id = 0 : id = 1;

            RenderShapeData new_portal = Portal::makePortal(translate, angle, rotate, scale, id);

            // add in overlay texture
            SceneFileMap &overlay = new_portal.primitive.material.textureMap;
            overlay.filename  = "scenefiles/mipmages/textures/portal/portal_spritesheet.png";
            overlay.isUsed    = true;     // renderer skips the overlay without this
            overlay.repeatU   = 0.125f;   // show one of the 8 frames across
            overlay.repeatV   = 1.0f;
            overlay.scrolling = true;
            overlay.stepU     = 128;      // one frame width per step
            overlay.stepV     = 0;
            overlay.fps       = 6.0f;     // jump frame to frame instead of sliding
            if (!overlay.filename.empty() && renderData.texture_cache.find(overlay.filename) == renderData.texture_cache.end()){
                renderData.texture_cache[overlay.filename] = SceneParser::loadTexture(overlay.filename);
            }

            // add in mask texture
            new_portal.primitive.portal.maskFile = "scenefiles/mipmages/textures/portal/circle_mask.png";
            const std::string &maskFile = "scenefiles/mipmages/textures/portal/circle_mask.png";
            if (!maskFile.empty() && renderData.texture_cache.find(maskFile) == renderData.texture_cache.end()){
                renderData.texture_cache[maskFile] = SceneParser::loadTexture(maskFile);
            }

            // need to find a way to link it to the last portal without a linked id
            // hardcode to 2 for now, but maybe we could do arbitrary portals later
            bool placed = false;
            if (renderData.portals.empty()){
                new_portal.primitive.portal.linkedTo = -1; // not linked, render failure mode
                placed = true;
            } else if (renderData.portals.size() == 1){
                renderData.portals.at(0).primitive.portal.linkedTo = 1; // link to newly created portal
                new_portal.primitive.portal.linkedTo = 0; // link to first portal created
                placed = true;
            }

            if (placed) {
                // GL setup that sceneChanged() does for portals from the scenefile: a quad mesh and two FBOs.
                // timerEvent isn't inside paintGL, so the GL context has to be made current first
                makeCurrent();
                new_portal.primitive.type = PrimitiveType::PRIMITIVE_QUAD;
                initMesh(new_portal.primitive, renderData.vbo_cashe[this->bufHandler.getMeshName(new_portal.primitive)]);
                for (FBOHandler &target : new_portal.primitive.portal.targets){
                    target.makeFBO(size().width() * m_devicePixelRatio, size().height() * m_devicePixelRatio);
                }
                doneCurrent();
                renderData.portals.push_back(new_portal);
            }
        }
        if (m_casting) {
            // forwards to the last frame and back again, so 2 times the length
            float castLength = 2.0f * (m_animations[1].frames.size() - 1);
            m_castFrame += m_animations[1].framesPerSecond * m_playSpeed * deltaTime;
            if (m_castFrame >= castLength) m_casting = false;
        }

        bool walking = glm::length(direction) > 0.0f;

        if (walking) {
            direction = glm::normalize(direction);

            // face the way it is going (the model faces +z when the angle is 0)
            m_characterAngle = std::atan2(direction.x, direction.z);

            // move, and play the animation forward by the same amount of time
            m_characterPos += direction * m_stepSpeed * m_playSpeed * deltaTime;

            // CLAMP CHARACTER POS TO CLEARING
            float dx = 0.f - m_characterPos.x;
            float dz = 0.f - m_characterPos.z;
            float dist = sqrt(dx * dx + dz * dz);
            if (dist > SCENE_RADIUS) {
                m_characterPos.x = - dx * SCENE_RADIUS / dist;
                m_characterPos.z = - dz * SCENE_RADIUS / dist;
            }

            m_walkFrame += m_animations[0].framesPerSecond * m_playSpeed * deltaTime;

            // fade from idle into walking over 0.2 seconds
            m_walkAmount = std::min(1.0f, m_walkAmount + deltaTime / 0.2f);
        } else {
            // key let go: fade back to idle over 0.2 seconds, the animation stays where it stopped
            m_walkAmount = std::max(0.0f, m_walkAmount - deltaTime / 0.2f);

            // fully idle again, so the next walk starts from the beginning of the clip
            if (m_walkAmount <= 0.0f) m_walkFrame = 0.0f;
        }

        poseCharacter();
    }

    update(); // asks for a PaintGL() call to occur

    // std::cout << "FPS: " << 1.f / deltaTime << std::endl;
}
// DO NOT EDIT
void Realtime::saveViewportImage(std::string filePath) {
    // Make sure we have the right context and everything has been drawn
    makeCurrent();

    GLint viewport[4];
    glGetIntegerv(GL_VIEWPORT, viewport);
    int fixedWidth = viewport[2];
    int fixedHeight = viewport[3];

    // Create Frame Buffer
    GLuint fbo;
    glGenFramebuffers(1, &fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);

    // Create a color attachment texture
    GLuint texture;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, fixedWidth, fixedHeight, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texture, 0);

    // Optional: Create a depth buffer if your rendering uses depth testing
    GLuint rbo;
    glGenRenderbuffers(1, &rbo);
    glBindRenderbuffer(GL_RENDERBUFFER, rbo);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT, fixedWidth, fixedHeight);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, rbo);

    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        std::cerr << "Error: Framebuffer is not complete!" << std::endl;
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        return;
    }

    // Render to the FBO
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glViewport(0, 0, fixedWidth, fixedHeight);

    // FOG BG
    glClearColor(settings.m_bgColor.r, settings.m_bgColor.g, settings.m_bgColor.b, 1.f); // SETS BACKGROUND COLOR

    // Clear and render your scene here
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    paintGL();

    // Read pixels from framebuffer
    std::vector<unsigned char> pixels(fixedWidth * fixedHeight * 3);
    glReadPixels(0, 0, fixedWidth, fixedHeight, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());

    // Unbind the framebuffer to return to default rendering to the screen
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    // Convert to QImage
    QImage image(pixels.data(), fixedWidth, fixedHeight, QImage::Format_RGB888);
    QImage flippedImage = image.mirrored(); // Flip the image vertically

    // Save to file using Qt
    QString qFilePath = QString::fromStdString(filePath);
    if (!flippedImage.save(qFilePath)) {
        std::cerr << "Failed to save image to " << filePath << std::endl;
    }

    // Clean up
    glDeleteTextures(1, &texture);
    glDeleteRenderbuffers(1, &rbo);
    glDeleteFramebuffers(1, &fbo);
}