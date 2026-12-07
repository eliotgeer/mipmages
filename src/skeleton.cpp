#include "skeleton.h"

// ------------------- matrices for joint movement

// builds a matrix that moves things by t
// glm is column major so it is m[column][row]
static glm::mat4 translationMatrix(glm::vec3 t) {
    glm::mat4 m = glm::mat4(1.0f);
    m[3][0] = t.x;
    m[3][1] = t.y;
    m[3][2] = t.z;
    return m;
}

// ------------------- building the skeleton with correct hierarchy

int Skeleton::addJoint(const std::string &name, int parent, glm::vec3 offset) {
    Joint joint;
    joint.name = name;
    joint.parent = parent;
    joint.offset = offset;
    joint.rotation = glm::mat4(1.0f);
    joint.world = glm::mat4(1.0f);
    joint.inverseBind = glm::mat4(1.0f);
    m_joints.push_back(joint); // putting new joint to the back of the vector of joints creating the hierarchy
    return static_cast<int>(m_joints.size()) - 1;
}

// ------------------- posing and actual joint rotation

// ANIMATION TURNS: replaces the pose of one joint instead of adding a turn on top of it
void Skeleton::setJointPose(int index, glm::vec3 offset, const glm::mat4 &rotation) {
    m_joints[index].offset = offset;
    m_joints[index].rotation = rotation;
}

// ------------------- forward kinematics (translation movement)

// local matrix = first turn the joint, then move it out to where it sits on its parent
glm::mat4 Skeleton::localMatrix(int index) const {
    const Joint &joint = m_joints[index];
    return translationMatrix(joint.offset) * joint.rotation;
}

// the hierarchy walk
// parents are always stored before their children, so by the time i reach a joint
// its parent's world matrix is already done
void Skeleton::updateWorldMatrices() {
    for (int i = 0; i < jointCount(); i++) {
        Joint &joint = m_joints[i];
        if (joint.parent < 0) {
            // root has no parent, its local matrix is its world matrix
            joint.world = localMatrix(i);
        } else {
            // everything the parent did, then what this joint does
            joint.world = m_joints[joint.parent].world * localMatrix(i);
        }
    }
}

// ------------------- LINEAR SKINNING METHODS

// the bind pose is the pose the skeleton was in when the skin got attached to it
// i save the inverse of every joint's world matrix once here so i never invert per frame
void Skeleton::setBindPose() {
    updateWorldMatrices();
    for (Joint &joint : m_joints) {
        joint.inverseBind = glm::inverse(joint.world);
    }
}

// skin matrix = where the joint is now * undo where the joint was in the bind pose
// in the bind pose this comes out as the identity, so the skin does not move
std::vector<glm::mat4> Skeleton::skinMatrices() const {
    std::vector<glm::mat4> matrices;
    matrices.reserve(m_joints.size());
    for (const Joint &joint : m_joints) {
        matrices.push_back(joint.world * joint.inverseBind);
    }
    return matrices;
}
