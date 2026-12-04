#version 330 core

// Separable Gaussian blur (9-tap).

in vec2 vUv;
out vec4 FragColor;

uniform sampler2D uImage;
uniform vec2 uDirection;   // (1/w, 0) or (0, 1/h)

void main() {
    vec2 texel = uDirection;
    vec3 result = texture(uImage, vUv).rgb * 0.227027;
    result += texture(uImage, vUv + texel * 1.3846).rgb * 0.316216;
    result += texture(uImage, vUv - texel * 1.3846).rgb * 0.316216;
    result += texture(uImage, vUv + texel * 3.2308).rgb * 0.070270;
    result += texture(uImage, vUv - texel * 3.2308).rgb * 0.070270;
    FragColor = vec4(result, 1.0);
}
