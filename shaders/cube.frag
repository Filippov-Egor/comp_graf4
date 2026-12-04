#version 450

layout(location = 0) in vec3 fragPos;
layout(location = 1) in vec3 fragNormal;
layout(location = 2) in vec2 fragTexCoord;
layout(location = 3) flat in int fragSamplingMode;
layout(location = 4) in vec4 fragLightSpacePos;

// ---------- Dynamic Model UBO (binding 0) ----------
layout(set = 0, binding = 0) uniform ModelUBO {
    mat4 model;
    vec4 albedoTint;
} modelUbo;

// ---------- Global lighting UBO (binding 1) ----------
layout(set = 0, binding = 1) uniform LightingUBO {
    vec3  lightDir;
    float lightIntensity;
    vec3  lightColor;
    float ambientIntensity;

    vec3  ambientColor;
    float shininess;

    vec3  specularColor;
    float _pad0;

    vec3  viewPos;
    int   pointCount;

    int   spotCount;
    float _pad1;
    float _pad2;
    float _pad3;
} ubo;

// ---------- Point lights SSBO (binding 2) ----------
struct PointLight {
    vec3  position;
    float intensity;
    vec3  color;
    float _pad;
};

layout(std430, set = 0, binding = 2) readonly buffer PointLights {
    PointLight pointLights[];
};

// ---------- Spot lights SSBO (binding 3) ----------
struct SpotLight {
    vec3  position;
    float intensity;
    vec3  color;
    float innerCutoff;
    vec3  direction;
    float outerCutoff;
};

layout(std430, set = 0, binding = 3) readonly buffer SpotLights {
    SpotLight spotLights[];
};

// ---------- Texture (binding 4) ----------
layout(set = 0, binding = 4) uniform sampler2D albedoSampler;
layout(set = 0, binding = 5) uniform sampler2DShadow shadowMap;

layout(location = 0) out vec4 outColor;

// ---------- Non-trivial: Triplanar mapping ----------
// Projects the texture onto the three world axes and blends by normal.
// Very noticeable: texture sticks to world axes instead of mesh UVs.
vec3 triplanarSample(vec3 worldPos, vec3 worldNormal, float scale) {
    vec3 blend = abs(normalize(worldNormal));
    blend = pow(blend, vec3(4.0));          // sharpen blend
    blend /= (blend.x + blend.y + blend.z + 1e-5);

    vec3 xProj = texture(albedoSampler, worldPos.yz * scale).rgb;
    vec3 yProj = texture(albedoSampler, worldPos.xz * scale).rgb;
    vec3 zProj = texture(albedoSampler, worldPos.xy * scale).rgb;

    return xProj * blend.x + yProj * blend.y + zProj * blend.z;
}

vec3 calcBlinnPhong(vec3 N, vec3 L, vec3 V, vec3 lightColor, float intensity, vec3 albedo) {
    vec3 H = normalize(L + V);
    float diff = max(dot(N, L), 0.0);
    float spec = pow(max(dot(N, H), 0.0), ubo.shininess);

    vec3 diffuse  = diff * lightColor * intensity * albedo;
    vec3 specular = spec * lightColor * intensity * ubo.specularColor;
    return diffuse + specular;
}


float calculateShadow(vec4 lightSpacePosition) {
    vec3 projCoords = lightSpacePosition.xyz / lightSpacePosition.w;
    projCoords.xy = projCoords.xy * 0.5 + 0.5;

    if (projCoords.z <= 0.0 || projCoords.z >= 1.0 ||
        projCoords.x < 0.0 || projCoords.x > 1.0 ||
        projCoords.y < 0.0 || projCoords.y > 1.0) {
        return 1.0;
    }

    // sampler2DShadow performs the depth comparison using VK_COMPARE_OP_LESS.
    float bias = max(0.0005 * (1.0 - dot(normalize(fragNormal), normalize(-ubo.lightDir))), 0.00005);
    return texture(shadowMap, vec3(projCoords.xy, projCoords.z - bias));
}

void main() {
    vec3 N = normalize(fragNormal);
    vec3 V = normalize(ubo.viewPos - fragPos);

    // Choose sampling method
    vec3 texColor;
    if (fragSamplingMode == 1) {
        // Non-trivial: world-space triplanar
        texColor = triplanarSample(fragPos, N, 0.35);
    } else {
        // Ordinary mesh UVs
        texColor = texture(albedoSampler, fragTexCoord).rgb;
    }

    vec3 albedo = texColor * modelUbo.albedoTint.rgb;

    // Ambient
    vec3 result = ubo.ambientColor * ubo.ambientIntensity * albedo;

    // Directional
    vec3 Ldir = normalize(-ubo.lightDir);
    float shadow = calculateShadow(fragLightSpacePos);
    result += calcBlinnPhong(N, Ldir, V, ubo.lightColor, ubo.lightIntensity, albedo) * shadow;

    // Point lights
    for (int i = 0; i < ubo.pointCount; ++i) {
        PointLight pl = pointLights[i];
        vec3 L = pl.position - fragPos;
        float dist = length(L);
        L = normalize(L);
        float attenuation = 1.0 / (1.0 + dist * dist);
        result += calcBlinnPhong(N, L, V, pl.color, pl.intensity, albedo) * attenuation;
    }

    // Spot lights
    for (int i = 0; i < ubo.spotCount; ++i) {
        SpotLight sl = spotLights[i];
        vec3 L = sl.position - fragPos;
        float dist = length(L);
        L = normalize(L);
        float attenuation = 1.0 / (1.0 + dist * dist);

        float theta = dot(L, normalize(-sl.direction));
        float epsilon = sl.innerCutoff - sl.outerCutoff;
        float intensitySpot = clamp((theta - sl.outerCutoff) / epsilon, 0.0, 1.0);

        result += calcBlinnPhong(N, L, V, sl.color, sl.intensity, albedo) * attenuation * intensitySpot;
    }

    outColor = vec4(result, 1.0);
}
