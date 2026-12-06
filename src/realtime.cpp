#include "realtime.h"

#include <QCoreApplication>
#include <QMouseEvent>
#include <QKeyEvent>
#include <iostream>
#include <algorithm>
#include <numbers>
#include "glm/gtx/transform.hpp"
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
}

// called when new scene is loaded in
void Realtime::initMesh(ScenePrimitive &primitive, const std::vector<GLfloat> &data){
    primitive.numVertices = data.size() / 8; // Change 6 to 8 for uvs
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

    GLsizei stride = 8*sizeof(GLfloat);

    //position
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, 0);

    //normals
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void*>(3 * sizeof(GLfloat)));

    //normals
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void*>(6 * sizeof(GLfloat)));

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
            // float offset = primitive.instancer.offset;
            glm::vec3 transform_offset = primitive.instancer.offset;
            float scale_variation = primitive.instancer.scale_variation; // 0 to 1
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

                // float scale = static_cast<float>((rand() % 20) / 100.0 + 0.05);
                float scale = 1.f + 1.f * scale_variation * randNeg1to1();
                model = glm::scale(model, glm::vec3(scale));
                // float rotAngle = static_cast<float>((rand() % 360));
                // model = glm::rotate(model, rotAngle, glm::vec3(0.4f, 0.6f, 0.8f));
                float xAngle = randNeg1to1() * rotation_variation.x * (2 * std::numbers::pi);
                float yAngle = randNeg1to1() * rotation_variation.y * (2 * std::numbers::pi);
                float zAngle = randNeg1to1() * rotation_variation.z * (2 * std::numbers::pi);
                model = glm::rotate(model, xAngle, glm::vec3(1.f, 0.f, 0.f)); // ROTATE X
                model = glm::rotate(model, yAngle, glm::vec3(0.f, 1.f, 0.f)); // ROTATE Y
                model = glm::rotate(model, zAngle, glm::vec3(0.f, 0.f, 1.f)); // ROTATE Z
                // TODO: ROTATE AND SCALE
                // float scale = static_cast<float>((rand() % 20) / 100.0 + 0.05);
                // model = Camera::getScalingMatrix(x, y, z) * model;
                // model = glm::scale(model, glm::vec3(scale));
                // // 3. rotation: add random rotation around a (semi)randomly picked rotation axis vector
                // float rotAngle = static_cast<float>((rand() % 360));
                // model = glm::rotate(model, rotAngle, glm::vec3(0.4f, 0.6f, 0.8f));
                // 4. now add to list of matrices
                primitive.modelMatrices.push_back(model);
            }

            std::cout << "RADIUS " << radius << std::endl;
            std::cout << "RANDOMNESS " << randomness << std::endl;
            std::cout << "MATRICES " << primitive.modelMatrices.size() << std::endl;
            std::cout << "OFFSET " << transform_offset.x << "/" << transform_offset.y << "/" << transform_offset.z << std::endl;
            std::cout << "SCALE " << scale_variation << std::endl;
            std::cout << "ROTATION " << rotation_variation.x << "/" << rotation_variation.y << "/" << rotation_variation.z << std::endl;

            glGenBuffers(1, &primitive.instanceVBO);
            glBindBuffer(GL_ARRAY_BUFFER, primitive.instanceVBO);
            glBufferData(GL_ARRAY_BUFFER, primitive.modelMatrices.size() * sizeof(glm::mat4), primitive.modelMatrices.data(), GL_STATIC_DRAW);
            break;
        }
        }
    }

    // ================== Returning to Default State
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}

// called whenever vbo data needs to update, but number of vbos does not change
void Realtime::updateMesh(ScenePrimitive &primitive, const std::vector<GLfloat> &data){
    primitive.numVertices = data.size() / 8;

    glBindBuffer(GL_ARRAY_BUFFER, primitive.vbo); // Task 6
    glBufferData(GL_ARRAY_BUFFER, sizeof(GLfloat) * data.size(), data.data(), GL_STATIC_DRAW); // Task 9
    glBindBuffer(GL_ARRAY_BUFFER, 0); // Task 14
}

void Realtime::paintGL() {
    // Students: anything requiring OpenGL calls every frame should be done here
    glm::vec2 screenSize(size().width() * m_devicePixelRatio, size().height() * m_devicePixelRatio);

    GLint screenFBO = 0;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &screenFBO);

    // 1. render what you see through each portal into that portal's FBO.
    for (const RenderShapeData &portal : renderData.portals){
        // get pointer to entrance portal and the one linked to it
        const ScenePortal &enter = portal.primitive.portal;
        const RenderShapeData *linked = Portal::findById(renderData.portals, enter.linkedTo);

        // catching an unlinked portal: one level from the player's view, unclipped (acts like a window)
        if (!linked) {
            m_renderer.renderScene(renderData, m_shader, camera.view_matrix, camera.projection_matrix,
                                   glm::vec4(0.0f), enter.targets[0].m_fbo, screenSize, m_time);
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
                                   clipPlane, enter.targets[writeTarget].m_fbo, screenSize, m_time);
            // render portals
            m_renderer.renderPortals(renderData, m_portalShader, screenSize,
                                     levelViews[i], camera.projection_matrix,
                                     clipPlane, &enter, sampleTarget);
        }
    }

    // 2. render the main view to the screen
    m_renderer.renderScene(renderData, m_shader, camera.view_matrix, camera.projection_matrix,
                           glm::vec4(0), static_cast<GLuint>(screenFBO), screenSize, m_time);

    // 3. draw portals on top, each sampling its own FBO (renderScene clears the screen, so this goes last)
    m_renderer.renderPortals(renderData, m_portalShader, screenSize, camera.view_matrix, camera.projection_matrix);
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
    this->doneCurrent();
}

void Realtime::sceneChanged() {
    this->makeCurrent();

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

void Realtime::mouseMoveEvent(QMouseEvent *event) {
    if (m_mouseDown) {
        int posX = event->position().x();
        int posY = event->position().y();
        int deltaX = posX - m_prev_mouse_pos.x;
        int deltaY = posY - m_prev_mouse_pos.y;
        m_prev_mouse_pos = glm::vec2(posX, posY);

        // Use deltaX and deltaY here to rotate
        if (std::abs(deltaX) > 0 || std::abs(deltaY) > 0){
            KeyHandler::updateCameraRot(this->camera, deltaX, deltaY);
        }

        update(); // asks for a PaintGL() call to occur
    }
}

void Realtime::timerEvent(QTimerEvent *event) {
    int elapsedms   = m_elapsedTimer.elapsed();
    float deltaTime = elapsedms * 0.001f;
    m_time += deltaTime;
    m_elapsedTimer.restart();

    // Use deltaTime and m_keyMap here to move around
    KeyHandler::updateCameraPos(this->camera, m_keyMap, deltaTime);

    update(); // asks for a PaintGL() call to occur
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
