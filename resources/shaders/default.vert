#version 330 core

layout (location = 0) in vec3 o_pos;
layout (location = 1) in vec3 o_normal;
layout (location = 2) in vec2 o_uvs;
layout (location = 3) in vec4 boneWeights;   // how much each of the 4 joints pulls on this vertex
layout (location = 4) in ivec4 boneIndices;  // which 4 joints those are

out vec3 w_pos;
out vec3 w_normal;
out vec2 w_uvs;

uniform mat4 ctm;
uniform mat4 inverse_ctm;

uniform mat4 view;
uniform mat4 projection;

// world-space clip plane (n, d): geometry where dot(n, p) + d < 0 is clipped.
// Only takes effect while GL_CLIP_DISTANCE0 is enabled (the portal-view passes).
uniform vec4 clipPlane;

// skinning: off for normal shapes, on for a mesh that follows a skeleton
uniform bool useSkinning;
uniform mat4 boneMatrices[50];

void main() {
   vec4 pos = vec4(o_pos, 1.0);
   vec3 nor = o_normal;

   if (useSkinning) {
      // linear blend skinning: mix the matrices of the 4 joints by their weights
      mat4 skin = boneWeights.x * boneMatrices[boneIndices.x]
                + boneWeights.y * boneMatrices[boneIndices.y]
                + boneWeights.z * boneMatrices[boneIndices.z]
                + boneWeights.w * boneMatrices[boneIndices.w];

      // move the vertex and turn its normal the same way
      pos = skin * vec4(o_pos, 1.0);
      nor = mat3(skin) * o_normal;
   }

   // compute world space positions

   vec4 world_pos = ctm * pos;
   w_pos = world_pos.xyz;
   w_normal = normalize(mat3(transpose(inverse_ctm)) * nor);
   w_uvs = o_uvs;

   // signed distance to the clip plane; negative = clipped
   gl_ClipDistance[0] = dot(world_pos, clipPlane);

   // transform to clip space
   gl_Position = projection * view * world_pos;
}