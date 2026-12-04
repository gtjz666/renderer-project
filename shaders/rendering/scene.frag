#version 330 core
in vec3 vPosition;
in vec3 vNormal;
in vec3 vColor;
in vec4 vShadow;
layout(location = 0) out vec4 outColor;
layout(location = 1) out vec4 outNormal;
uniform vec3 uEye;
uniform vec3 uSun;
uniform int uToon, uBands, uClip, uShadows;
uniform sampler2D uShadow;
uniform float uClipHeight;
float visibility(vec3 n) {
    if (uShadows == 0)
        return 1.;
    vec3 p = vShadow.xyz / vShadow.w * .5 + .5;
    if (any(lessThan(p, vec3(0))) || any(greaterThan(p, vec3(1))))
        return 1.;
    float bias = max(.0018 * (1. - dot(n, uSun)), .00035), sum = 0.;
    vec2 texel = 1. / vec2(textureSize(uShadow, 0));
    for (int y = -1; y <= 1; y++)
        for (int x = -1; x <= 1; x++)
            sum += p.z - bias <= texture(uShadow, p.xy + vec2(x, y) * texel).r ? 1. : 0.;
    return sum / 9.;
}
void main() {
    if (uClip == 1 && vPosition.y < uClipHeight + .01)
        discard;
    vec3 n = normalize(vNormal), view = normalize(uEye - vPosition);
    float diffuse = max(dot(n, uSun), 0.), shadow = visibility(n);
    if (uToon == 1)
        diffuse = floor(diffuse * float(uBands)) / float(max(uBands - 1, 1));
    diffuse = clamp(diffuse, 0., 1.);
    float spec = pow(max(dot(n, normalize(uSun + view)), 0.), 64.);
    if (uToon == 1)
        spec = step(.55, spec) * .55;
    vec3 light = vec3(.30, .39, .44) + vec3(1.15, .99, .76) * diffuse * mix(.30, 1., shadow);
    vec3 c = vColor * light + vec3(.28, .24, .15) * spec * shadow;
    float haze = 1. - exp(-length(uEye - vPosition) * .008);
    outColor = vec4(mix(c, vec3(.44, .64, .67), haze), 1);
    outNormal = vec4(n, 1);
}
