#version 330 core

// Water shading: planar reflection + fresnel + deep/shallow tint +
// sun specular highlight + foam on wave crests + fog.

in vec3 vWorldPos;
in vec2 vUv;
in float vWaveHeight;

out vec4 FragColor;

uniform vec3 uCameraPos;
uniform vec3 uSunDirection;
uniform vec3 uSunColor;
uniform float uSunIntensity;
uniform sampler2D uReflection;    // scene reflected above the water plane
uniform vec2 uResolution;
uniform float uTime;
uniform vec3 uDeepColor;
uniform vec3 uShallowColor;
uniform vec3 uAmbientColor;
uniform float uAmbientIntensity;

uniform float uFogDensity;
uniform vec3 uFogColor;

float hash(vec2 p) {
    return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453);
}

float noise(vec2 p) {
    vec2 i = floor(p), f = fract(p);
    f = f * f * (3.0 - 2.0 * f);
    return mix(mix(hash(i), hash(i + vec2(1, 0)), f.x),
               mix(hash(i + vec2(0, 1)), hash(i + vec2(1, 1)), f.x), f.y);
}

void main() {
    // Small-scale normal detail from animated noise
    vec2 nUv = vWorldPos.xz * 0.35;
    float t = uTime * 0.6;
    float e = 0.12;
    float h0 = noise(nUv + vec2(t, t * 0.7)) + noise(nUv * 2.7 - vec2(t * 1.3, t));
    float hx = noise(nUv + vec2(e, 0.0) + vec2(t, t * 0.7)) + noise((nUv + vec2(e, 0.0)) * 2.7 - vec2(t * 1.3, t));
    float hz = noise(nUv + vec2(0.0, e) + vec2(t, t * 0.7)) + noise((nUv + vec2(0.0, e)) * 2.7 - vec2(t * 1.3, t));
    vec3 N = normalize(vec3(-(hx - h0) * 1.6, 1.0, -(hz - h0) * 1.6));

    vec3 V = normalize(uCameraPos - vWorldPos);

    // Screen-space reflection lookup, distorted by the ripple normal
    vec2 screenUv = gl_FragCoord.xy / uResolution;
    vec2 distort = N.xz * 0.035;
    vec3 reflection = texture(uReflection, screenUv + distort).rgb;

    // Fresnel
    float fresnel = pow(1.0 - max(dot(N, V), 0.0), 3.0);
    fresnel = mix(0.02, 1.0, fresnel);

    // Base water body color, slightly lit by the sky
    vec3 body = mix(uDeepColor, uShallowColor, clamp(vWaveHeight * 1.5 + 0.5, 0.0, 1.0));
    body += uAmbientColor * uAmbientIntensity * 0.06;

    // Sun specular (GGX-ish highlight on the ripples)
    vec3 L = normalize(uSunDirection);
    vec3 H = normalize(V + L);
    float spec = pow(max(dot(N, H), 0.0), 220.0) * 2.5;
    float glitter = pow(max(dot(N, H), 0.0), 900.0) * 6.0;

    // Foam on wave crests
    float foam = smoothstep(0.55, 0.95, vWaveHeight) * (0.5 + 0.5 * noise(nUv * 6.0 + vec2(t)));
    vec3 foamColor = vec3(0.9, 0.95, 0.97) * (uAmbientIntensity + 0.4);

    vec3 color = mix(body, reflection, clamp(fresnel, 0.0, 0.92));
    color += uSunColor * uSunIntensity * (spec + glitter) * max(L.y + 0.05, 0.0);
    color = mix(color, foamColor, clamp(foam, 0.0, 0.7));

    // Fog
    float dist = length(uCameraPos - vWorldPos);
    float fog = 1.0 - exp(-uFogDensity * uFogDensity * dist * dist);
    color = mix(color, uFogColor, clamp(fog, 0.0, 1.0));

    FragColor = vec4(color, 1.0);
}
