#version 330 core

layout (location = 0) in vec3 o_pos;
layout (location = 1) in vec3 o_normal;
layout (location = 2) in vec2 o_uvs;
layout (location = 3) in vec3 tangent;
layout (location = 4) in vec3 bitangent;

layout (location = 5) in mat4 o_offsetMatrix; // MODEL MATRIX OFFSET

out vec3 w_pos;
out vec3 w_normal;
out vec2 w_uvs;
out mat3 TBN;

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

   mat4 model_matrix = ctm * o_offsetMatrix;
   vec4 world_pos = model_matrix * vec4(o_pos, 1.0);
   w_pos = world_pos.xyz;
   w_normal = normalize(transpose(inverse(mat3x3(model_matrix))) * o_normal);
   w_uvs = o_uvs;

   // signed distance to the clip plane; negative = clipped
   gl_ClipDistance[0] = dot(world_pos, clipPlane);

   // transform to clip space
   gl_Position = projection * view * world_pos;

   // TANGENT CALCS
   vec3 T = normalize(vec3(model_matrix * vec4(tangent,         0.0)));
   vec3 B = normalize(vec3(model_matrix * vec4(bitangent,       0.0)));
   vec3 N = w_normal;
   TBN = mat3(T, B, N);
}