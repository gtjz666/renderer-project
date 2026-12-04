#version 330 core
in vec2 vUV;
out vec4 outColor;
uniform sampler2D uColor, uNormal, uDepth;
uniform int uOutline;
uniform float uOutlineWidth, uExposure;
float linearDepth(float d) {
    float z = d * 2. - 1.;
    return 2. * .1 * 120. / (120. + .1 - z * (120. - .1));
}
void main() {
    vec3 c = texture(uColor, vUV).rgb;
    float edge = 0.;
    if (uOutline == 1) {
        vec2 texel = uOutlineWidth / vec2(textureSize(uColor, 0));
        float depth = linearDepth(texture(uDepth, vUV).r);
        vec4 n = texture(uNormal, vUV);
        for (int y = -1; y <= 1; y++)
            for (int x = -1; x <= 1; x++) {
                vec2 uv = clamp(vUV + vec2(x, y) * texel, vec2(0), vec2(1));
                float other = linearDepth(texture(uDepth, uv).r);
                vec4 nn = texture(uNormal, uv);
                bool bothWater = n.a > .25 && n.a < .75 && nn.a > .25 && nn.a < .75;
                if (!bothWater)
                    edge = max(edge, step(.018, abs(depth - other) / max(min(depth, other), .2)));
                if (n.a > .9 && nn.a > .9)
                    edge = max(edge, step(.38, 1. - dot(n.xyz, nn.xyz)));
            }
        c = mix(c, vec3(.024, .043, .052), edge * .90);
    }
    c = vec3(1) - exp(-c * uExposure);
    outColor = vec4(pow(max(c, vec3(0)), vec3(1. / 2.2)), 1);
}
