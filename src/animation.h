#ifndef ANIMATION_H
#define ANIMATION_H

#include <string>
#include <vector>
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>

#include "skeleton.h"

// the pose of one joint at one moment
struct JointPose {
    glm::vec3 offset;    // where it sits, measured from its parent
    glm::quat rotation;  // how it is turned, stored as a quaternion (4 numbers) so it blends nicely
};

// the pose of the whole skeleton at one moment, one JointPose per joint
typedef std::vector<JointPose> Frame;

class Animation
{
public:
    std::string name;                 // the name of the action in blender
    std::vector<Frame> frames;        // one pose of the whole skeleton per frame
    float framesPerSecond = 24.0f;

    // the pose at a frame number that can have a fraction
    // 6.5 means half way between frame 6 and frame 7
    Frame poseAt(float frame) const;

    // the in-between of two poses: t = 0 gives a, t = 1 gives b, 0.5 is half way
    static Frame blend(const Frame &a, const Frame &b, float t);

    // puts the skeleton in a pose
    static void apply(Skeleton &skeleton, const Frame &pose);

    // reads every animation out of a .skin file (the part after the vertices)
    static void loadFromFile(const std::string &path, std::vector<Animation> &animations);
};

#endif // ANIMATION_H
