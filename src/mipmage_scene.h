#ifndef MIPMAGE_SCENE_H
#define MIPMAGE_SCENE_H

#include "realtime.h"
#include <string>
class MipmageScene
{
public:
    MipmageScene(Realtime *realtime);

    std::string m_sceneFilePath;
    Realtime *m_realtime;
private:

};

#endif // MIPMAGE_SCENE_H
