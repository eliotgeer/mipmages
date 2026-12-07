#include "animation.h"

#include <cmath>
#include <fstream>
#include <iostream>

// ------------------- poses

// the in-between of two poses, done one joint at a time
Frame Animation::blend(const Frame &a, const Frame &b, float t) {
    Frame result;
    for (int i = 0; i < static_cast<int>(a.size()); i++) {
        JointPose pose;

        // positions blend in a straight line
        pose.offset = a[i].offset * (1.0f - t) + b[i].offset * t;

        // rotations blend along the shortest turn between them
        pose.rotation = glm::normalize(glm::slerp(a[i].rotation, b[i].rotation, t));

        result.push_back(pose);
    }
    return result;
}

Frame Animation::poseAt(float frame) const {
    // which two frames am i between, and how far along (0 = on the first, 1 = on the second)
    int first = static_cast<int>(std::floor(frame));
    int second = first + 1;

    // exactly on the last frame there is no frame after it
    if (second > static_cast<int>(frames.size()) - 1) second = first;
    float t = frame - first;

    return blend(frames[first], frames[second], t);
}

void Animation::apply(Skeleton &skeleton, const Frame &pose) {
    for (int i = 0; i < skeleton.jointCount(); i++) {
        // the skeleton stores a turn as a matrix, so the quaternion gets converted here
        skeleton.setJointPose(i, pose[i].offset, glm::mat4_cast(pose[i].rotation));
    }
    skeleton.updateWorldMatrices();
}

// ------------------- loading animations from a .skin file

// the animations come after the joints, the parts and the vertices in the file:
//   animations K
//   animation F fps loopStart walkSpeed name            (F = how many frames)
//   x y z  qw qx qy qz              (one line per joint, for every frame: F times the joint count)
void Animation::loadFromFile(const std::string &path, std::vector<Animation> &animations) {
    std::ifstream file(path);

    std::string word;
    std::string line;
    int version = 0;
    file >> word >> version;

    // skip over the joints, i only need to know how many there are
    int jointCount = 0;
    file >> word >> jointCount;
    std::getline(file, line);
    for (int i = 0; i < jointCount; i++) std::getline(file, line);

    // skip over the parts
    int partCount = 0;
    file >> word >> partCount;
    std::getline(file, line);
    for (int i = 0; i < partCount; i++) std::getline(file, line);

    // skip over the vertices
    int vertexCount = 0;
    file >> word >> vertexCount;
    std::getline(file, line);
    for (int i = 0; i < vertexCount; i++) std::getline(file, line);

    int animationCount = 0;
    file >> word >> animationCount;

    for (int a = 0; a < animationCount; a++) {
        Animation animation;
        int frameCount = 0;
        int loopStart = 0;       // my blender script also writes where the walk could repeat from
        float walkSpeed = 0.0f;  // and how fast the feet move. i read both so the line lines up, but i dont use them yet
        file >> word >> frameCount >> animation.framesPerSecond >> loopStart >> walkSpeed;
        std::getline(file, animation.name); // the name is the rest of the line

        for (int f = 0; f < frameCount; f++) {
            Frame frame;
            for (int j = 0; j < jointCount; j++) {
                JointPose pose;
                float w, x, y, z;
                file >> pose.offset.x >> pose.offset.y >> pose.offset.z >> w >> x >> y >> z;
                pose.rotation = glm::quat(w, x, y, z); // glm wants w first
                frame.push_back(pose);
            }
            animation.frames.push_back(frame);
        }

        std::cout << "loaded animation" << animation.name << ": " << frameCount
                  << " frames at " << animation.framesPerSecond << " frames per second" << std::endl;
        animations.push_back(animation);
    }
}