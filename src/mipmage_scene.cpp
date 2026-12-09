#include "mipmage_scene.h"
#include "realtime.h"
#include "settings.h"

MipmageScene::MipmageScene(Realtime *realtime) {
    // TODO: CREATE SCENE ON PROGRAM START`
    m_realtime = realtime;

    m_sceneFilePath = "scenefiles/mipmages/final_scene/mipmage_scene_reduced.json";
    m_wizardFilePath = "scenefiles/mipmages/animation/wizard.skin";

    // LOAD SCENE
    settings.sceneFilePath = m_sceneFilePath;
    realtime->sceneChanged();

    // SETTINGS
    settings.farPlane = 100;
    settings.shapeParameter1 = 10;
    settings.shapeParameter2 = 20;
    settings.portalDepth = 2;
    realtime->settingsChanged();

    settings.m_fogColor = glm::vec4(1.0, 1.0, 1.0, 0.075);

    // TODO: CREATE WIZARD
    settings.sceneFilePath = m_wizardFilePath;
    realtime->sceneChanged();
}
