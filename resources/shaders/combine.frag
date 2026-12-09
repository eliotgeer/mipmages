#version 330 core

in vec2 uv;
out vec4 fragColor;

uniform sampler2D scene;   // the normal picture
uniform sampler2D glow;    // the bright parts after blurring
uniform float strength;    // how much of the glow gets added

uniform sampler2D depthTexture; // DEPTH BUFFER TEXTURE

// CAMERA
uniform float near;
uniform float far;
uniform vec3 fog_color;
uniform float fog_density;

// SETTINGS
uniform bool bloomEnabled;
uniform bool fogEnabled;

// DEPTH TESTING
float linearizeDepth(float depth) {
    float z = depth * 2.0 - 1.0;
    return (2.f * near * far) / (far + near - z * (far - near));
}
float logisticDepth(float depth, float steepness, float offset) {
    float z = linearizeDepth(depth);
    return (1.f / (1.f + exp(-steepness * (z - offset))));
}
float exponentialDepth(float depth, float amount) {
    float z = linearizeDepth(depth);
    return 1.f - exp(- amount * z);
}

void main() {

    // FOG
    vec3 sceneColor = texture(scene, uv).rgb;
    if (fogEnabled) {
        float z = texture(depthTexture, uv).r;
        float depth = exponentialDepth(z, fog_density);
        // fragColor = mix(texture(scene, uv), vec4(fog_color, 1.0), depth);
        sceneColor = vec3(mix(texture(scene, uv), vec4(fog_color, 1.0), depth));
    }

    if (bloomEnabled) {
        vec3 glowColor  = texture(glow, uv).rgb;
        // adding light on top of light is what makes it look like it glows
        // fragColor = vec4(sceneColor + glowColor * strength, 1.0);
        sceneColor += glowColor * strength;
    }

    fragColor = vec4(sceneColor, 1.0);
}
