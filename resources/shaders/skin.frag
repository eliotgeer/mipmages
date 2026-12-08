#version 330 core

// the fragment shader of the skinned character (mipmage!)
// same phong lighting as default.frag, but his color always comes from his texture

#define MAX_LIGHTS 8

struct Light {
    int type;        // 0 = point, 1 = directional, 2 = spot

    vec3 color;
    vec3 function;   // attenuation function

    vec3 pos;
    vec3 dir;

    float penumbra;  // only for spot lights, in radians
    float angle;     // only for spot lights, in radians
};

in vec3 w_pos;
in vec3 w_normal;
in vec2 w_uvs;

out vec4 fragColor;

uniform float ka;
uniform float ks;
uniform vec4 camera_pos;

uniform sampler2D texSampler;

uniform int numLights;
uniform Light lights[MAX_LIGHTS];

// how shiny he is
const vec3 shine = vec3(0.3);
const float shininess = 20.0;

void main() {
   vec3 N = normalize(w_normal);
   vec3 dirToCam = normalize(vec3(camera_pos) - w_pos);

   // his color at this spot, looked up in his image
   vec3 texColor = texture(texSampler, w_uvs).rgb;

   // ambient
   vec3 illumination = ka * texColor;

   // for each light
   for (int i = 0; i < numLights; i++){
      Light light = lights[i];
      float f_att = 1; // attenuation factor
      vec3 L;          // direction from this spot to the light

      if (light.type == 1){ // directional light
         L = normalize(-light.dir);
      } else { // point or spot light
         float distance = length(light.pos - w_pos);
         f_att = min(1.0, 1.0 / (light.function.x + distance * light.function.y + (distance * distance) * light.function.z));
         L = normalize(light.pos - w_pos);

         if (light.type == 2){ // spot light
            float angleToFrag = acos(clamp(dot(normalize(light.dir), -L), -1.0, 1.0));
            float innerAngle = light.angle - light.penumbra;

            if (angleToFrag > light.angle) {
               f_att = 0.0; // outside the cone
            } else if (angleToFrag > innerAngle) {
               // smooth falloff across the penumbra
               float t = (angleToFrag - innerAngle) / light.penumbra;
               f_att *= (1.0 - (-2.0 * t * t * t + 3.0 * t * t));
            }
         }
      }

      // diffuse
      float d_intensity = clamp(dot(N, L), 0, 1);
      vec3 diffuse = texColor * d_intensity;

      // specular
      vec3 specular = vec3(0);
      if (d_intensity > 0.0f){
         vec3 r = normalize(reflect(-L, N));
         specular = ks * shine * pow(clamp(dot(r, dirToCam), 0.0, 1.0), shininess);
      }

      illumination += f_att * light.color * (diffuse + specular);
   }

   fragColor = vec4(clamp(illumination, 0.0, 1.0), 1.0);
}
