#version 330 core

// Editor ground grid with distance fade.

in vec3 vWorldPos;
out vec4 FragColor;

uniform vec3 uCameraPos;
uniform float uGridSize;

float gridLine(vec2 p, float scale) {
    vec2 grid = abs(fract(p / scale - 0.5) - 0.5) / fwidth(p / scale);
    return 1.0 - min(min(grid.x, grid.y) + 0.15, 1.0);
}

void main() {
    vec2 p = vWorldPos.xz;
    float minor = gridLine(p, 1.0) * 0.25;
    float major = gridLine(p, 5.0) * 0.6;
    float axisX = 1.0 - min(abs(p.y / fwidth(p.y)) + 0.05, 1.0); // X axis (z=0)
    float axisZ = 1.0 - min(abs(p.x / fwidth(p.x)) + 0.05, 1.0); // Z axis (x=0)

    vec3 color = vec3(0.55);
    color += vec3(0.85, 0.3, 0.3) * axisX;
    color += vec3(0.3, 0.5, 0.95) * axisZ;

    float alpha = max(max(minor, major), max(axisX, axisZ));

    float dist = length(uCameraPos.xz - p);
    float fade = 1.0 - smoothstep(uGridSize * 0.4, uGridSize * 0.95, dist);

    FragColor = vec4(color, alpha * fade);
    if (FragColor.a < 0.01) discard;
}
