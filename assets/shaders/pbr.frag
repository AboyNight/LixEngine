#version 330 core

// Physically-based shading (Cook-Torrance GGX) + sun shadows (PCF) +
// point lights + analytic sky ambient + exponential fog.

in vec3 vWorldPos;
in vec3 vNormal;
in vec2 vUv;
in vec4 vLightSpacePos;

out vec4 FragColor;

uniform vec3 uCameraPos;
uniform vec3 uAlbedo;
uniform float uMetallic;
uniform float uRoughness;
uniform vec3 uEmissive;
uniform float uEmissiveIntensity;
uniform sampler2D uAlbedoMap;
uniform bool uHasAlbedoMap;
uniform vec2 uTiling;

uniform vec3 uSunDirection;   // towards sun
uniform vec3 uSunColor;
uniform float uSunIntensity;
uniform bool uSunShadows;
uniform sampler2D uShadowMap;

uniform int uPointLightCount;
uniform vec3 uPointLightPos[8];
uniform vec3 uPointLightColor[8];
uniform float uPointLightRange[8];

uniform int uSpotLightCount;
uniform vec3 uSpotLightPos[8];
uniform vec3 uSpotLightDir[8];
uniform vec3 uSpotLightColor[8];
uniform float uSpotLightRange[8];
uniform float uSpotLightInner[8];
uniform float uSpotLightOuter[8];

uniform vec3 uAmbientColor;
uniform float uAmbientIntensity;

uniform float uFogDensity;
uniform vec3 uFogColor;

const float PI = 3.14159265359;

float distributionGGX(vec3 N, vec3 H, float roughness) {
    float a = roughness * roughness;
    float a2 = a * a;
    float NdotH = max(dot(N, H), 0.0);
    float NdotH2 = NdotH * NdotH;
    float d = (NdotH2 * (a2 - 1.0) + 1.0);
    return a2 / (PI * d * d + 1e-7);
}

float geometrySmith(float NdotV, float NdotL, float roughness) {
    float r = roughness + 1.0;
    float k = (r * r) / 8.0;
    float gV = NdotV / (NdotV * (1.0 - k) + k);
    float gL = NdotL / (NdotL * (1.0 - k) + k);
    return gV * gL;
}

vec3 fresnelSchlick(float cosTheta, vec3 F0) {
    return F0 + (1.0 - F0) * pow(clamp(1.0 - cosTheta, 0.0, 1.0), 5.0);
}

float shadowFactor(vec4 lightSpacePos) {
    if (!uSunShadows) return 0.0;
    vec3 proj = lightSpacePos.xyz / lightSpacePos.w;
    proj = proj * 0.5 + 0.5;
    if (proj.z > 1.0) return 0.0;
    float shadow = 0.0;
    vec2 texel = 1.0 / vec2(textureSize(uShadowMap, 0));
    for (int x = -2; x <= 2; ++x) {
        for (int y = -2; y <= 2; ++y) {
            float depth = texture(uShadowMap, proj.xy + vec2(x, y) * texel).r;
            shadow += (proj.z - 0.0015 > depth) ? 1.0 : 0.0;
        }
    }
    return shadow / 25.0;
}

void main() {
    vec3 albedo = uAlbedo;
    if (uHasAlbedoMap) {
        albedo *= texture(uAlbedoMap, vUv * uTiling).rgb;
    }
    albedo = pow(albedo, vec3(2.2)); // treat input as sRGB-ish

    vec3 N = normalize(vNormal);
    vec3 V = normalize(uCameraPos - vWorldPos);

    vec3 F0 = mix(vec3(0.04), albedo, uMetallic);
    vec3 lo = vec3(0.0);

    // Main sun light ----------------------------------------------------------
    vec3 L = normalize(uSunDirection);
    vec3 H = normalize(V + L);
    float NdotL = max(dot(N, L), 0.0);
    float NdotV = max(dot(N, V), 0.0);
    float NdotH = max(dot(N, H), 0.0);
    if (NdotL > 0.0) {
        float d = distributionGGX(N, H, uRoughness);
        float g = geometrySmith(NdotV, NdotL, uRoughness);
        vec3 f = fresnelSchlick(NdotV, F0);
        vec3 spec = (d * g * f) / max(4.0 * NdotV * NdotL, 1e-4);
        vec3 kd = (1.0 - f) * (1.0 - uMetallic);
        vec3 radiance = uSunColor * uSunIntensity * max(NdotL, 0.0);
        float sh = 1.0 - shadowFactor(vLightSpacePos);
        lo += (kd * albedo / PI + spec) * radiance * sh;
    }

    // Point lights ------------------------------------------------------------
    for (int i = 0; i < uPointLightCount; ++i) {
        vec3 toLight = uPointLightPos[i] - vWorldPos;
        float dist = length(toLight);
        if (dist > 0.001) {
            L = toLight / dist;
            H = normalize(V + L);
            NdotL = max(dot(N, L), 0.0);
            if (NdotL > 0.0) {
                float range = max(uPointLightRange[i], 0.1);
                float window = pow(clamp(1.0 - pow(dist / range, 4.0), 0.0, 1.0), 2.0);
                float att = window / max(dist * dist, 0.04);
                float d = distributionGGX(N, H, uRoughness);
                float g = geometrySmith(NdotV, NdotL, uRoughness);
                vec3 f = fresnelSchlick(NdotV, F0);
                vec3 spec = (d * g * f) / max(4.0 * NdotV * NdotL, 1e-4);
                vec3 kd = (1.0 - f) * (1.0 - uMetallic);
                vec3 radiance = uPointLightColor[i] * att * max(NdotL, 0.0);
                lo += (kd * albedo / PI + spec) * radiance;
            }
        }
    }

    for (int i = 0; i < uSpotLightCount; ++i) {
        vec3 toLight = uSpotLightPos[i] - vWorldPos;
        float dist = length(toLight);
        if (dist > 0.001) {
            L = toLight / dist;
            H = normalize(V + L);
            NdotL = max(dot(N, L), 0.0);
            float cosTheta = dot(-L, uSpotLightDir[i]);
            float cone = smoothstep(uSpotLightOuter[i], uSpotLightInner[i], cosTheta);
            if (NdotL > 0.0 && cone > 0.0) {
                float range = max(uSpotLightRange[i], 0.1);
                float window = pow(clamp(1.0 - pow(dist / range, 4.0), 0.0, 1.0), 2.0);
                float att = window / max(dist * dist, 0.04) * cone;
                float d = distributionGGX(N, H, uRoughness);
                float g = geometrySmith(NdotV, NdotL, uRoughness);
                vec3 f = fresnelSchlick(NdotV, F0);
                vec3 spec = (d * g * f) / max(4.0 * NdotV * NdotL, 1e-4);
                vec3 kd = (1.0 - f) * (1.0 - uMetallic);
                vec3 radiance = uSpotLightColor[i] * att * max(NdotL, 0.0);
                lo += (kd * albedo / PI + spec) * radiance;
            }
        }
    }

    // Ambient sky light (hemisphere-ish approximation) ------------------------
    float upness = 0.5 + 0.5 * N.y;
    vec3 ambient = uAmbientColor * uAmbientIntensity * albedo * upness;

    vec3 color = ambient + lo + uEmissive * uEmissiveIntensity;

    // Exponential fog ---------------------------------------------------------
    float dist = length(uCameraPos - vWorldPos);
    float fog = 1.0 - exp(-uFogDensity * uFogDensity * dist * dist);
    color = mix(color, uFogColor, clamp(fog, 0.0, 1.0));

    FragColor = vec4(color, 1.0);
}
