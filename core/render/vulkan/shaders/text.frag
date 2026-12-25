#version 450

layout(location = 0) in vec2 vUv;
layout(location = 1) in float vColored;
layout(location = 2) in vec4 vColor;
layout(location = 3) flat in vec3 vShape;
layout(location = 0) out vec4 outColor;

layout(set = 0, binding = 0) uniform sampler2D uGrayAtlas;
layout(set = 0, binding = 1) uniform sampler2D uColorAtlas;

layout(push_constant) uniform PushConstants {
    vec4 windowSize;
    vec4 color;
} pc;

void main() {
    if (vShape.x < 0.0) {
        float radius = -1.0 - vShape.x;
        vec2 q = abs(vUv) - vShape.yz + radius;
        float d = length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - radius;
        float edge = max(fwidth(d), 0.75);
        float alpha = 1.0 - smoothstep(-edge, edge, d);
        if (alpha <= 0.0) discard;
        outColor = vec4(vColor.rgb, vColor.a * alpha);
        return;
    }
    if (vColored > 0.5) {
        vec4 sampleColor = texture(uColorAtlas, vUv);
        if (sampleColor.a <= 0.0) {
            discard;
        }
        outColor = sampleColor * vColor.a;
    } else {
        float alpha = texture(uGrayAtlas, vUv).r;
        if (alpha <= 0.0) {
            discard;
        }
        outColor = vec4(vColor.rgb, vColor.a * alpha);
    }
}
