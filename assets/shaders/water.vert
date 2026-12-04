#version 330 core

// Gerstner wave displacement for the water surface.

layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec2 aUv;

uniform mat4 uModel;
uniform mat4 uViewProj;
uniform float uTime;
uniform float uWaveScale;
uniform float uWaveSpeed;

out vec3 vWorldPos;
out vec2 vUv;
out float vWaveHeight;

// Gerstner wave: returns displaced position, accumulates normal into acc.
vec3 gerstner(vec2 xz, vec2 dir, float steepness, float wavelength, float time,
              inout vec3 tangentAcc, inout vec3 binormalAcc) {
    float k = 2.0 * 3.14159265 / wavelength;
    float c = sqrt(9.8 / k);
    vec2 d = normalize(dir);
    float f = k * (dot(d, xz) - c * time);
    float a = steepness / k;

    tangentAcc += vec3(
        -d.x * d.x * steepness * sin(f),
        d.x * steepness * cos(f),
        -d.x * d.y * steepness * sin(f));
    binormalAcc += vec3(
        -d.x * d.y * steepness * sin(f),
        d.y * steepness * cos(f),
        -d.y * d.y * steepness * sin(f));

    return vec3(d.x * a * cos(f), a * sin(f), d.y * a * cos(f));
}

void main() {
    vec2 xz = aPos.xz;
    vec3 tangent = vec3(1.0, 0.0, 0.0);
    vec3 binormal = vec3(0.0, 0.0, 1.0);
    float t = uTime * uWaveSpeed;

    vec3 p = vec3(xz.x, 0.0, xz.y);
    float s = uWaveScale;

    p += gerstner(xz, vec2( 1.0,  0.3), 0.25 * s, 22.0, t, tangent, binormal);
    p += gerstner(xz, vec2(-0.6,  1.0), 0.20 * s, 13.0, t, tangent, binormal);
    p += gerstner(xz, vec2( 0.9, -0.7), 0.15 * s, 7.0,  t, tangent, binormal);
    p += gerstner(xz, vec2(-0.3, -1.0), 0.10 * s, 4.0,  t, tangent, binormal);

    vec3 world = (uModel * vec4(p, 1.0)).xyz;
    vWaveHeight = p.y;
    vWorldPos = world;
    vUv = aUv;
    gl_Position = uViewProj * vec4(world, 1.0);
}
