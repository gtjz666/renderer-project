#version 330 core
in vec3 vPosition, vNormal;
in vec4 vReflection;
layout(location = 0) out vec4 outColor;
layout(location = 1) out vec4 outNormal;
uniform sampler2D uScene, uDepth, uReflection;
uniform vec3 uEye, uSun;
uniform float uTime, uDistortion;
uniform int uReflectionOn, uFoam;
float linearDepth(float d) {
    float z = d * 2. - 1.;
    return 2. * .1 * 120. / (120. + .1 - z * (120. - .1));
}
void main() {
    vec3 n = normalize(vNormal);
    // Small normal detail is an analytic visual approximation, independent of the mesh.
    n = normalize(n + vec3(sin(vPosition.z * 10. + uTime * 1.5), 0, cos(vPosition.x * 12. - uTime)) * 0.035);
    vec3 view = normalize(uEye - vPosition);
    vec2 size = vec2(textureSize(uScene, 0));
    vec2 uv = gl_FragCoord.xy / size;
    float surface = linearDepth(gl_FragCoord.z);
    vec2 refractUV = clamp(uv + n.xz * uDistortion, vec2(.002), vec2(.998));
    if (linearDepth(texture(uDepth, refractUV).r) < surface)
        refractUV = uv;
    float thickness = max(linearDepth(texture(uDepth, refractUV).r) - surface, 0.);
    vec3 transmission = exp(-vec3(.85, .23, .12) * thickness);
    vec3 waterColor = vec3(.035, .28, .29);
    vec3 refracted = texture(uScene, refractUV).rgb * transmission + waterColor * (1. - transmission);
    vec2 reflectUV = vReflection.xy / vReflection.w * .5 + .5 + n.xz * uDistortion * .55;
    vec3 reflected = texture(uReflection, clamp(reflectUV, vec2(.002), vec2(.998))).rgb;
    if (uReflectionOn == 0)
        reflected = mix(vec3(.5, .72, .75), vec3(.2, .45, .62), max(n.y, 0.));
    float fresnel = .02 + .98 * pow(1. - max(dot(n, view), 0.), 5.);
    vec3 c = mix(refracted, reflected, fresnel);
    float spec = pow(max(dot(n, normalize(view + uSun)), 0.), 180.);
    c += vec3(1.6, 1.3, .7) * spec;
    if (uFoam == 1) {
        float shore = 1. - smoothstep(.02, .23, thickness);
        float pattern = .5 + .5 * sin(vPosition.x * 15. + sin(vPosition.z * 13.) + uTime * 2.);
        c = mix(c, vec3(.8, .9, .82), shore * pattern * .8);
    }
    outColor = vec4(c, 1);
    outNormal = vec4(n, .5);
}
