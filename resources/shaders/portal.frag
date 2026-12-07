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


// texture information
uniform sampler2D overlaySampler;
uniform bool useTexture;
uniform float repeatU;
uniform float repeatV;

uniform bool scrolling;
uniform float stepU; // pixels to move horizontally per second (or per frame if fps > 0)
uniform float stepV; // pixels to move vertically per second (or per frame if fps > 0)
uniform float fps;   // 0 = smooth scrolling; > 0 = discrete jumps, fps times per second
uniform float time;

// portal mask: black (0) = portal view, white (1) = background shows through
uniform sampler2D maskSampler;
uniform bool useMask;

void main() {
   // complement of blue (0, 0.4, 1) is orange (1, 0.6, 0)
   vec3 color = isSecond ? vec3(1.0) - portalColor : portalColor;

   // base portal: test color, mixed with the fbo view by `blend` when there is a view
   vec3 portalResult = color;
   if (hasView) {
      vec3 viewColor = texture(texSampler, gl_FragCoord.xy / screenSize).rgb;
      portalResult = (1-blend)*color + blend*viewColor;
   }

   // masks portal fbo (overlay texture not affected)
   float portalAlpha = useMask ? 1.0 - texture(maskSampler, w_uvs).r : 1.0;
   vec3  outColor = portalResult * portalAlpha;
   float outAlpha = portalAlpha;

   // overlay texture: drawn on top, with its alpha deciding how much of the portal shows through
   // (alpha = 0 -> portal fully visible, alpha = 1 -> overlay fully covers it)
   if (useTexture){

      vec2 tiledUV = vec2(w_uvs.x * repeatU, w_uvs.y * repeatV);
      if (scrolling){
         // move UV to the correct scrolling offset
         vec2 texSize = vec2(textureSize(overlaySampler, 0));
         // smooth: step is px/sec, so multiply by seconds.
         // stepped: step is px/frame, so multiply by the whole number of frames elapsed.
         float t = (fps > 0.0) ? floor(time * fps) : time;
         vec2 offset  = vec2(stepU, stepV) * t / texSize;
         tiledUV += fract(offset);
      }

      vec4 overlay = texture(overlaySampler, tiledUV);
      outColor = overlay.rgb + outColor * (1.0 - overlay.a);
      outAlpha = overlay.a   + outAlpha * (1.0 - overlay.a);
   }

   // fully see-through: don't write depth, or portals behind this one would be hidden
   if (outAlpha < 0.01) discard;
   fragColor = vec4(outColor, outAlpha);
}
