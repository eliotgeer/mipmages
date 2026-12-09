#version 330 core

// the vertex shader of the skinned character (the wizard). it is separate from default.vert
// so that changes to the shapes' shader can not break him

layout (location = 0) in vec3 o_pos;
layout (location = 1) in vec3 o_normal;
layout (location = 2) in vec2 o_uvs;
layout (location = 3) in vec4 boneWeights;   // how much each of the 4 joints pulls on this vertex
layout (location = 4) in ivec4 boneIndices;  // which 4 joints those are

out vec3 w_pos;
out vec3 w_normal;
out vec2 w_uvs;
out float w_lantern;   // 1 when this vertex follows the hand that holds the lantern, 0 otherwise

uniform mat4 view;
uniform mat4 projection;

// same clip plane as default.vert, so he gets cut correctly in the portal passes
uniform vec4 clipPlane;

// one matrix per joint: where the joint is now * undo where it was in the bind pose
uniform mat4 boneMatrices[50];

// lantern: joint 15 is hand.R in mipmages skeleton, the hand that holds the lantern
const int lanternJoint = 15;

void main() {
   // linear blend skinning: mix the matrices of the 4 joints by their weights
   mat4 skin = boneWeights.x * boneMatrices[boneIndices.x]
             + boneWeights.y * boneMatrices[boneIndices.y]
             + boneWeights.z * boneMatrices[boneIndices.z]
             + boneWeights.w * boneMatrices[boneIndices.w];

   // the skin matrices already put him where he stands in the scene, so there is no ctm
   vec4 world_pos = skin * vec4(o_pos, 1.0);
   w_pos = world_pos.xyz;
   w_normal = normalize(mat3(skin) * o_normal);
   w_uvs = o_uvs;

   // lantern: boneIndices.x is the joint that pulls on this vertex the most, boneWeights.x is how much
   w_lantern = (boneIndices.x == lanternJoint && boneWeights.x > 0.5) ? 1.0 : 0.0;

   // signed distance to the clip plane; negative = clipped
   gl_ClipDistance[0] = dot(world_pos, clipPlane);

   gl_Position = projection * view * world_pos;
}