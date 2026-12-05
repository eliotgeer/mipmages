#ifndef KEYHANDLER_H
#define KEYHANDLER_H

#include "camera.h"
#include <QtCore/qnamespace.h>
class KeyHandler
{
public:
    KeyHandler();
    static void updateCameraPos(Camera &camera, std::unordered_map<Qt::Key, bool> &key_map, float deltaTime);
    static void updateCameraRot(Camera &camera, int deltaX, int deltaY);
};

#endif // KEYHANDLER_H
