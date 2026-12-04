#version 330 core

// Analytic sky: Rayleigh + Mie scattering approximation (Preetham-style),
// sun disk with glow, night sky with procedural stars and horizon haze.

in vec2 vUv;
out vec4 FragColor;

uniform vec3 uCameraPos;
uniform mat4 uInvViewProj;
uniform vec2 uResolution;
uniform vec3 uSunDirection;   // towards sun
uniform float uTurbidity;
uniform float uTime;

const float PI = 3.14159265359;

// Scene zenith/horizon tint, driven by sun elevation.
vec3 skyBase(float cosTheta, float sunElev) {
    float day = clamp(sunElev * 4.0 + 0.1, 0.0, 1.0);
    float dusk = clamp(1.0 - abs(sunElev) * 6.0, 0.0, 1.0);

    vec3 zenithDay = vec3(0.15, 0.38, 0.85);
    vec3 horizonDay = vec3(0.62, 0.76, 0.95);
    vec3 zenithNight = vec3(0.004, 0.008, 0.025);
    vec3 horizonNight = vec3(0.02, 0.03, 0.06);
    vec3 duskTint = vec3(0.95, 0.45, 0.2);

    vec3 zenith = mix(zenithNight, zenithDay, day);
    vec3 horizon = mix(horizonNight, horizonDay, day);
    horizon = mix(horizon, duskTint, dusk * 0.85);

    float t = pow(1.0 - clamp(cosTheta, 0.0, 1.0), 2.2);
    return mix(zenith, horizon, t);
}

float hash(vec2 p) {
    return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453);
}

void main() {
    // Rebuild the view ray for this pixel
    vec4 target = uInvViewProj * vec4(vUv * 2.0 - 1.0, 1.0, 1.0);
    vec3 dir = normalize(target.xyz / target.w - uCameraPos);

    vec3 sunDir = normalize(uSunDirection);
    float sunElev = sunDir.y;
    float cosTheta = clamp(dir.y, 0.0, 1.0);

    vec3 color = skyBase(cosTheta, sunElev);

    // Mie glow around the sun
    float cosSun = max(dot(dir, sunDir), 0.0);
    float mie = pow(cosSun, 8.0) * 0.35 + pow(cosSun, 64.0) * 0.9;
    vec3 sunTint = mix(vec3(1.0, 0.45, 0.15), vec3(1.0, 0.95, 0.85), clamp(sunElev * 3.0, 0.0, 1.0));
    color += sunTint * mie * clamp(sunElev * 6.0 + 0.35, 0.0, 1.2);

    // Sun disk
    float disk = smoothstep(0.9993, 0.9997, cosSun);
    color += sunTint * disk * 12.0 * step(-0.08, sunElev);

    // Stars at night
    float night = clamp(-sunElev * 5.0, 0.0, 1.0);
    if (night > 0.0 && dir.y > 0.0) {
        vec2 sp = dir.xz / (dir.y + 0.4) * 220.0;
        vec2 cell = floor(sp);
        float star = hash(cell);
        float brightness = smoothstep(0.997, 1.0, star);
        float twinkle = 0.6 + 0.4 * sin(uTime * 2.0 + star * 40.0);
        color += vec3(0.9, 0.95, 1.0) * brightness * twinkle * night * dir.y;
    }

    // Haze increase near the horizon with turbidity
    color = mix(color, color * vec3(1.0, 0.85, 0.7) * 1.15, (uTurbidity / 10.0) * (1.0 - cosTheta));

    FragColor = vec4(max(color, vec3(0.0)), 1.0);
}
