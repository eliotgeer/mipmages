#ifndef SKELETON_H
#define SKELETON_H

#include <string>
#include <vector>
#include <glm/glm.hpp>

// one joint of the skeleton
struct Joint {
    std::string name;
    int parent;          // index of the parent joint, -1 means this is the root
    glm::vec3 offset;    // where this joint sits, measured from its parent
    glm::mat4 rotation;  // how much this joint is turned right now (identity = not turned)
    glm::mat4 world;     // where this joint ends up in the scene, filled in by updateWorldMatrices
    glm::mat4 inverseBind; // undoes where this joint was in the bind pose (the skinning uses this)
};

class Skeleton
{
public:
    // adds a joint and returns its index
    // the parent has to be added before its children!!! (tres important)
    int addJoint(const std::string &name, int parent, glm::vec3 offset);

    // ANIMATION: sets where a joint sits and how it is turned all at once (the animation uses this)
    void setJointPose(int index, glm::vec3 offset, const glm::mat4 &rotation);

    // the hierarchy walk: fills in world for every joint (moves the skeleton to world space basically
    void updateWorldMatrices();

    // the matrix of one joint by itself: move by offset, then turn
    glm::mat4 localMatrix(int index) const;

    // tiny return method written here so I didnt have to write more code
    // how many joints the skeleton has

    int jointCount() const { // the const basically means that this function does not change the skeleton we made prior
        return static_cast<int>(m_joints.size()); }

    //LINEAR SKINNING METHODS

    // remembers the pose the skeleton is in right now as the one the skin is attached in so like a reset pose
    // call this once, while the skeleton is in its rest pose
    void setBindPose();

    // one matrix per joint that moves a skin vertex from where it was to where it is now
    std::vector<glm::mat4> skinMatrices() const;

private:
    std::vector<Joint> m_joints;
};

#endif // SKELETON_H
