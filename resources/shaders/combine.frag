#version 330 core

in vec2 uv;
out vec4 fragColor;

uniform sampler2D scene;   // the normal picture
uniform sampler2D glow;    // the bright parts after blurring
uniform float strength;    // how much of the glow gets added

void main() {
    vec3 sceneColor = texture(scene, uv).rgb;
    vec3 glowColor  = texture(glow, uv).rgb;

    // adding light on top of light is what makes it look like it glows
    fragColor = vec4(sceneColor + glowColor * strength, 1.0);
}
