#ifndef SETTINGS_H
#define SETTINGS_H

#include "mainwindow.h"
#include <string>

struct Settings {
    std::string sceneFilePath;
    int shapeParameter1 = 1;
    int shapeParameter2 = 1;
    float nearPlane = 1;
    float farPlane = 1;
    int portalDepth = 10; // how many portals deep you can see through a portal
    bool perPixelFilter = false;
    bool kernelBasedFilter = false;
    bool extraCredit1 = false;
    bool extraCredit2 = false;
    bool extraCredit3 = false;
    bool extraCredit4 = false;

    glm::vec4 m_fogColor = glm::vec4(0.f);
    glm::vec3 m_bgColor = glm::vec3(0.f);

    bool m_bloomEnabled = false;
    bool m_fogEnabled = false;
    bool m_normalsEnabled = false;
};


// The global Settings object, will be initialized by MainWindow
extern Settings settings;

#endif // SETTINGS_H
