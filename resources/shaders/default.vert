#version 330 core

layout (location = 0) in vec3 o_pos;
layout (location = 1) in vec3 o_normal;
layout (location = 2) in vec2 o_uvs;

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

void main() {
   // compute world space positions

   vec4 world_pos = ctm * vec4(o_pos, 1.0);
   w_pos = world_pos.xyz;
   w_normal = normalize(mat3(transpose(inverse_ctm)) * o_normal);
   w_uvs = o_uvs;

   // signed distance to the clip plane; negative = clipped
   gl_ClipDistance[0] = dot(world_pos, clipPlane);

   // transform to clip space
   gl_Position = projection * view * world_pos;
}
