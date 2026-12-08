#version 330 core

layout (location = 0) in vec3 aPosition;

uniform mat4 uView;
uniform mat4 uProjection;
uniform mat4 uRotation;

out vec3 vDirection;

void main() {
    vDirection = aPosition;
    vec4 clip = uProjection * uView * uRotation * vec4(aPosition, 1.0);
    gl_Position = clip.xyww;
}
