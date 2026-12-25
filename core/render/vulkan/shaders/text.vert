#version 450

layout(location = 0) in vec4 corners[4];
layout(location = 4) in vec3 shape;
layout(location = 5) in vec4 aColor;

layout(location = 0) out vec2 vUv;
layout(location = 1) out float vColored;
layout(location = 2) out vec4 vColor;
layout(location = 3) flat out vec3 vShape;

layout(push_constant) uniform PushConstants {
    vec4 windowSize;
    vec4 color;
} pc;

void main() {
    const int indices[6] = int[6](0, 1, 2, 0, 2, 3);
    int i = indices[gl_VertexIndex];
    vec2 aPos = corners[i].xy;
    vUv = corners[i].zw;
    vColored = shape[min(i, 2)];
    vShape = shape;
    vColor = aColor;
    vec2 ndc = vec2((aPos.x / pc.windowSize.x) * 2.0 - 1.0,
                    (aPos.y / pc.windowSize.y) * 2.0 - 1.0);
    gl_Position = vec4(ndc, 0.0, 1.0);
}
