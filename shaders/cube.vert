#version 450

layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec3 inNormal;
layout(location = 2) in vec2 inTexCoord;

// Dynamic UBO: per-object data
layout(set = 0, binding = 0) uniform ModelUBO {
    mat4 model;
    vec4 albedoTint; // xyz = tint, w = sampling mode (0 = UV, 1 = triplanar)
} modelUbo;

// Global matrices + sampling mode via push constants
layout(push_constant) uniform PushConstants {
    mat4 viewProj;
    mat4 lightSpaceMatrix;

} pc;

layout(location = 0) out vec3 fragPos;
layout(location = 1) out vec3 fragNormal;
layout(location = 2) out vec2 fragTexCoord;
layout(location = 3) flat out int fragSamplingMode;
layout(location = 4) out vec4 fragLightSpacePos;

void main() {
    vec4 worldPos = modelUbo.model * vec4(inPosition, 1.0);
    fragPos = worldPos.xyz;
    fragNormal = normalize(mat3(modelUbo.model) * inNormal);
    fragTexCoord = inTexCoord;
    fragSamplingMode = int(modelUbo.albedoTint.w + 0.5);
    fragLightSpacePos = pc.lightSpaceMatrix * worldPos;

    gl_Position = pc.viewProj * worldPos;
}
