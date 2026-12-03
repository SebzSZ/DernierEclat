#version 330 core

layout (location = 0) in vec3 aPosition;

uniform mat4 uModel;
uniform mat4 uLightSpace;

// uLightSpace combina proyección y vista de la luz: ortográfica o perspectiva según su tipo.
void main() {
    gl_Position = uLightSpace * uModel * vec4(aPosition, 1.0);
}
