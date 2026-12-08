#version 330 core

in vec2 uv;
out vec4 fragColor;

uniform sampler2D image;   // the picture to blur
uniform bool horizontal;   // true = blur sideways, false = blur up and down

// how much each pixel counts: the middle one the most, then less and less going outwards
uniform float weight[5] = float[] (0.227027, 0.1945946, 0.1216216, 0.054054, 0.016216);

void main() {
    // how big one pixel of the picture is, in uv
    vec2 pixel = 1.0 / textureSize(image, 0);

    // start with the pixel itself
    vec3 result = texture(image, uv).rgb * weight[0];

    // then add 4 neighbors on each side
    for (int i = 1; i < 5; i++) {
        vec2 shift = horizontal ? vec2(pixel.x * i, 0.0) : vec2(0.0, pixel.y * i);
        result += texture(image, uv + shift).rgb * weight[i];
        result += texture(image, uv - shift).rgb * weight[i];
    }

    fragColor = vec4(result, 1.0);
}
