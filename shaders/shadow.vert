#version 450

layout(location = 0) in vec3 inPosition;

layout(set = 0, binding = 0) uniform ModelUBO {
    mat4 model;
    vec4 albedoTint;
} modelUbo;

layout(push_constant) uniform ShadowPushConstants {
    mat4 lightSpaceMatrix;
} pc;

void main() {
    gl_Position = pc.lightSpaceMatrix * modelUbo.model * vec4(inPosition, 1.0);
}
