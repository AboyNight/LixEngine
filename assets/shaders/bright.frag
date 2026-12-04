#version 330 core

// Bright-pass: keeps only HDR values above the threshold.

in vec2 vUv;
out vec4 FragColor;

uniform sampler2D uScene;
uniform float uThreshold;

void main() {
    vec3 c = texture(uScene, vUv).rgb;
    float brightness = dot(c, vec3(0.2126, 0.7152, 0.0722));
    float k = max(brightness - uThreshold, 0.0) / max(brightness, 1e-4);
    FragColor = vec4(c * k, 1.0);
}
