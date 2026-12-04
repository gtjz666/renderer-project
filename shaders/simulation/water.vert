#version 330 core
layout(location = 0) in vec3 position;
uniform mat4 uVP, uReflectionVP;
uniform float uTime, uAmplitude;
uniform float uWaterLevel;
uniform vec3 uWaveDir[4];
uniform vec3 uWaveParams[4];
out vec3 vPosition, vNormal;
out vec4 vReflection;
void main() {
    vec3 p = position, dx = vec3(1, 0, 0), dz = vec3(0, 0, 1);
    for (int i = 0; i < 4; i++) {
        vec2 d = normalize(uWaveDir[i].xz);
        float a = uWaveParams[i].x * uAmplitude, k = 6.2831853 / uWaveParams[i].y;
        float phase = k * dot(d, position.xz) - uWaveParams[i].z * uTime;
        float sn = sin(phase), c = cos(phase), q = .35;
        p += vec3(q * a * d.x * c, a * sn, q * a * d.y * c);
        dx += vec3(-q * a * k * d.x * d.x * sn, a * k * d.x * c, -q * a * k * d.y * d.x * sn);
        dz += vec3(-q * a * k * d.x * d.y * sn, a * k * d.y * c, -q * a * k * d.y * d.y * sn);
    }
    p.y += uWaterLevel;
    vPosition = p;
    vNormal = normalize(cross(dz, dx));
    vReflection = uReflectionVP * vec4(p, 1);
    gl_Position = uVP * vec4(p, 1);
}
