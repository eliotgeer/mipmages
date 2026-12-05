#version 330 core

// Portal fragment shader.
// For now this is a flat test color; later it will sample the portal's FBO texture.

in vec3 w_pos;
in vec3 w_normal;
in vec2 w_uvs;

out vec4 fragColor;

////// FOR TESTING PURPOSES
// base color of the pair (the "first" portal's color)
uniform vec3 portalColor;
uniform float blend;
/////////

uniform sampler2D texSampler;
uniform vec2 screenSize;   // viewport size in device pixels

// true for the second portal of a linked pair, which gets the complementary color
uniform bool isSecond;

// false when there is no view to show through this portal (the deepest recursion level,
// or a portal whose view isn't rendered at this level): draw the flat portal color instead
uniform bool hasView;

void main() {
   // complement of blue (0, 0.4, 1) is orange (1, 0.6, 0)
   vec3 color = isSecond ? vec3(1.0) - portalColor : portalColor;

   if (!hasView) {
      fragColor = vec4(color, 1.0);
      return;
   }

   vec3 texColor = texture(texSampler, gl_FragCoord.xy / screenSize).rgb;

   fragColor = vec4(((1-blend)*color + blend*texColor), 1.0);
}
