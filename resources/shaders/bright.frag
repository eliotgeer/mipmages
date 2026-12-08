#version 330 core

in vec2 uv;
out vec4 fragColor;

uniform sampler2D image;   // the scene
uniform float threshold;   // how bright a pixel has to be to glow

void main() {
    vec3 color = texture(image, uv).rgb;

    // how bright the eye sees this color (green counts the most, blue the least)
    float brightness = dot(color, vec3(0.2126, 0.7152, 0.0722));

    // bright pixels stay, everything else turns black
    if (brightness > threshold) {
        fragColor = vec4(color, 1.0);
    } else {
        fragColor = vec4(0.0, 0.0, 0.0, 1.0);
    }
}
