#version 330 core

// Final composite: bloom add + exposure + ACES tonemap + gamma.

in vec2 vUv;
out vec4 FragColor;

uniform sampler2D uScene;
uniform sampler2D uBloom;
uniform float uExposure;
uniform float uBloomStrength;

vec3 acesTonemap(vec3 x) {
    float a = 2.51;
    float b = 0.03;
    float c = 2.43;
    float d = 0.59;
    float e = 0.14;
    return clamp((x * (a * x + b)) / (x * (c * x + d) + e), 0.0, 1.0);
}

void main() {
    vec3 color = texture(uScene, vUv).rgb;
    vec3 bloom = texture(uBloom, vUv).rgb;
    color += bloom * uBloomStrength;
    color *= uExposure;
    color = acesTonemap(color);
    color = pow(color, vec3(1.0 / 2.2)); // gamma
    FragColor = vec4(color, 1.0);
}
