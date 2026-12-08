#version 330 core

#define MAX_LIGHTS 8 // support for 8 lights

struct Light {
    int type;

    vec3 color;
    vec3 function; // Attenuation function

    vec3 pos; // Position with CTM applied (Not applicable to directional lights)
    vec3 dir; // Direction with CTM applied (Not applicable to point lights)

    float penumbra; // Only applicable to spot lights, in RADIANS
    float angle;    // Only applicable to spot lights, in RADIANS
};

in vec3 w_pos;
in vec3 w_normal;
in vec2 w_uvs;
in mat3 TBN;

out vec4 fragColor;

uniform float ka;
uniform vec3 cAmbient;

uniform float kd;
uniform vec3 cDiffuse;

uniform float ks;
uniform float shininess;
uniform vec3 cSpecular;
uniform vec4 camera_pos;

uniform sampler2D texSampler;
uniform bool useTexture;
uniform float repeatU;
uniform float repeatV;
uniform float blend;
uniform bool textureAmbient; // true = the ambient light also takes its color from the texture (the skinned character uses this)

uniform sampler2D normSampler;
uniform bool useNormalMap;
uniform float repeatNormU;
uniform float repeatNormV;

uniform bool scrolling;
uniform float stepU; // pixels to move horizontally per second (or per frame if fps > 0)
uniform float stepV; // pixels to move vertically per second (or per frame if fps > 0)
uniform float fps;   // 0 = smooth scrolling; > 0 = discrete jumps, fps times per second
uniform float time;

uniform int numLights;
uniform Light lights[MAX_LIGHTS];

void main() {

   vec3 N;

   // NORMAL MAP
   if (useNormalMap) {
       N = texture(normSampler, w_uvs * vec2(repeatNormU, repeatNormV)).rgb * 2.0 - 1.0;
       N = normalize(TBN * w_normal);
   } else {
      N = normalize(w_normal);
   }

   // vec3 N = normalize(w_normal);
   vec3 dirToCam = normalize(vec3(camera_pos) - w_pos);

   // ambient
   vec3 illumination = ka * cAmbient;

   // textures
   vec3 diffuse_blend = kd*cDiffuse;
   if (useTexture){

      vec2 tiledUV = vec2(w_uvs.x * repeatU, w_uvs.y * repeatV);
      if (scrolling){
         // move UV to the correct scrolling offset
         vec2 texSize = vec2(textureSize(texSampler, 0));
         // smooth: step is px/sec, so multiply by seconds.
         // stepped: step is px/frame, so multiply by the whole number of frames elapsed.
         float t = (fps > 0.0) ? floor(time * fps) : time;
         vec2 offset  = vec2(stepU, stepV) * t / texSize;
         tiledUV += fract(offset);
      }

      vec3 texColor = texture(texSampler, tiledUV).rgb;
      diffuse_blend = (1-blend)*diffuse_blend + blend*texColor;

      // without this a textured surface turns one flat color wherever no light reaches it
      if (textureAmbient) illumination = ka * ((1-blend)*cAmbient + blend*texColor);
        }


   // for each light
   for (int i = 0; i < numLights; i++){
      Light light = lights[i];
      float f_att = 1; // attenuation factor
      vec3 L; // normalized direction from intersection point to light

      // calculate attenuation based on light type
      if (light.type == 1){ // directional light
         L = normalize(-light.dir);
      } else { // point or spot light
         float c1 = light.function.x;
         float c2 = light.function.y;
         float c3 = light.function.z;

         float distance = length(light.pos - w_pos);

         f_att = min(1.0, 1.0 / (c1 + distance * c2 + (distance * distance) * c3));

         L = normalize(light.pos - w_pos);

         if (light.type == 2){ // spot light
            vec3 spotDir = normalize(light.dir);
            float angleToFrag = acos(clamp(dot(spotDir, -L), -1.0, 1.0));
            float innerAngle = light.angle - light.penumbra;

            if (angleToFrag > light.angle) {
               f_att = 0.0; // Outside outer cone
            } else if (angleToFrag > innerAngle) {
               // Smooth cubic falloff across penumbra
               float t = (angleToFrag - innerAngle) / light.penumbra;
               float falloff = -2.0 * t * t * t + 3.0 * t * t;
               f_att *= (1.0 - falloff);
            }
         }
      }

      // diffuse
      float d_intensity = clamp(dot(N, L), 0, 1);
      vec3 diffuse = diffuse_blend*d_intensity;

      // specular
      vec3 specular = vec3(0);
      if (d_intensity > 0.0f){
         vec3 r = normalize(reflect(-L, N));
         float s_intensity = (shininess > 0.0) ? pow(clamp(dot(r, dirToCam), 0.0, 1.0), shininess) : 1.0;
         specular = ks*cSpecular*s_intensity;
      }

      illumination += f_att * light.color * (diffuse + specular);
      //illumination = vec3(f_att);
   }

   fragColor = vec4(clamp(illumination, 0.0, 1.0), 1.0);

}
