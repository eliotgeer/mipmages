#version 330 core

// one corner of the rectangle that covers the whole screen, x and y go from -1 to 1
layout(location = 0) in vec2 corner;

// where this corner is on the picture, x and y go from 0 to 1
out vec2 uv;

void main() {
    uv = corner * 0.5 + 0.5;
    gl_Position = vec4(corner, 0.0, 1.0);
}
