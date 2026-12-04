#version 330 core
in vec2 vUV;
layout(location = 0) out vec4 outColor;
layout(location = 1) out vec4 outNormal;
uniform vec3 uForward, uRight, uUp, uSun;
uniform float uAspect, uTanFov;
void main() {
    vec2 p = vUV * 2. - 1.;
    vec3 ray = normalize(uForward + uRight * p.x * uAspect * uTanFov + uUp * p.y * uTanFov);
    vec3 sky = mix(vec3(.69, .82, .76), vec3(.20, .48, .62), smoothstep(-.15, .75, ray.y));
    float sun = pow(max(dot(ray, uSun), 0.), 600.);
    float clouds = sin(ray.x * 17. + sin(ray.z * 10.)) * sin(ray.z * 21. + ray.x * 4.);
    sky = mix(sky, vec3(.86, .9, .82), smoothstep(.38, .8, clouds) * smoothstep(.1, .4, ray.y) * .35);
    outColor = vec4(sky + vec3(2.3, 1.8, 1.0) * sun, 1);
    outNormal = vec4(0);
}
