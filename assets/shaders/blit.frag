#version 330 core

// Simple texture copy to the default framebuffer.

in vec2 vUv;
out vec4 FragColor;

uniform sampler2D uImage;

void main() {
    FragColor = vec4(texture(uImage, vUv).rgb, 1.0);
}
