#include "mipmage_scene.h"
#include "realtime.h"
#include "settings.h"

MipmageScene::MipmageScene(Realtime *realtime) {
    // TODO: CREATE SCENE ON PROGRAM START`
    m_realtime = realtime;

    m_sceneFilePath = ":/scenefiles/mipmages/final_scene/mipmage_scene_water.json";
    m_wizardFilePath = ":/scenefiles/mipmages/animation/wizard.skin";

    // LOAD SCENE
    settings.sceneFilePath = m_sceneFilePath;
    realtime->sceneChanged();

    // SETTINGS
    settings.farPlane = 100;
    settings.shapeParameter1 = 20;
    settings.shapeParameter2 = 25;
    realtime->settingsChanged();

    // TODO: CREATE WIZARD
    settings.sceneFilePath = m_wizardFilePath;
    realtime->sceneChanged();
}
