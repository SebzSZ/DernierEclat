#version 330 core

layout (location = 0) in vec3 aPosition;

uniform mat4 uModel;
uniform mat4 uLightSpace;

out vec3 vWorldPosition;

// La posición mundial permite calcular distancia radial; uLightSpace corresponde a la cara actual.
void main() {
    vec4 world = uModel * vec4(aPosition, 1.0);
    vWorldPosition = world.xyz;
    gl_Position = uLightSpace * world;
}
