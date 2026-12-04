#version 330 core
layout(location = 0) in vec3 position;
layout(location = 1) in vec3 normal;
layout(location = 2) in vec3 color;
uniform mat4 uVP;
uniform mat4 uLightVP;
out vec3 vPosition;
out vec3 vNormal;
out vec3 vColor;
out vec4 vShadow;
void main() {
    vPosition = position;
    vNormal = normal;
    vColor = color;
    vShadow = uLightVP * vec4(position, 1);
    gl_Position = uVP * vec4(position, 1);
}
