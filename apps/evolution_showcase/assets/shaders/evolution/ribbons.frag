void mainImage(out vec4 fragColor, in vec2 fragCoord) {
    vec2 uv = (fragCoord - 0.5 * iResolution.xy) / iResolution.y;
    vec3 color = vec3(0.025, 0.045, 0.085);
    for (int i = 0; i < 6; ++i) {
        float layer = float(i);
        float y = 0.18 * sin(uv.x * 3.4 + iTime * 0.5 + layer * 0.45);
        y += 0.13 * cos(uv.x * 5.0 - iTime * 0.25 + layer);
        y += (layer - 2.5) * 0.065;
        float line = 0.005 / (abs(uv.y - y) + 0.006);
        vec3 ink = mix(vec3(0.22, 0.40, 1.0), vec3(0.20, 0.95, 0.85),
                       0.5 + 0.5 * sin(layer + uTone * 5.0));
        color += ink * line * 0.32;
    }
    color *= 1.0 - 0.25 * length(uv);
    fragColor = vec4(color, 1.0);
}
