#version 330 core

layout (location = 0) in vec3 aPosition;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec2 aUV;

uniform mat4 uModel;
uniform mat4 uView;
uniform mat4 uProjection;
uniform mat4 uDirectionalSpace;
uniform mat4 uSpotSpace[MAX_SPOT_LIGHTS];

out vec3 vPosition;
out vec3 vNormal;
out vec2 vUV;
out vec4 vDirectionalPosition;
out vec4 vSpotPosition[MAX_SPOT_LIGHTS];

void main() {
    // La iluminación compara posiciones y normales en espacio mundial.
    vec4 world = uModel * vec4(aPosition, 1.0);
    vPosition = world.xyz;
    // La inversa transpuesta mantiene la normal perpendicular a la superficie
    // incluso con escalas no uniformes; se normaliza después de interpolarla.
    vNormal = transpose(inverse(mat3(uModel))) * aNormal;
    vUV = aUV;
    // Conserva las coordenadas homogéneas de luz; la división por w se hace en lit.frag.
    vDirectionalPosition = uDirectionalSpace * world;
    for (int i = 0; i < MAX_SPOT_LIGHTS; ++i)
        vSpotPosition[i] = uSpotSpace[i] * world;
    gl_Position = uProjection * uView * world;
}
