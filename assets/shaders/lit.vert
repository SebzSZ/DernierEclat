#version 330 core

layout (location = 0) in vec3 aPosition;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec2 aUV;
layout (location = 3) in vec4 aTangent;
layout (location = 4) in ivec4 aBoneIds;
layout (location = 5) in vec4 aBoneWeights;

out vec4 vTangent;
out vec3 vPosition;
out vec3 vNormal;
out vec2 vUV;
out vec4 vDirectionalPosition;
out vec4 vSpotPosition[MAX_SPOT_LIGHTS];

layout(std140) uniform SkinPalette { mat4 uBones[MAX_SKIN_BONES]; };

uniform mat4 uModel;
uniform mat4 uView;
uniform mat4 uProjection;
uniform mat4 uDirectionalSpace;
uniform mat4 uSpotSpace[MAX_SPOT_LIGHTS];
uniform bool uSkinned;

mat4 skinMatrix() {
    if (!uSkinned || dot(aBoneWeights, vec4(1)) < 0.00001)
        return mat4(1);

    return uBones[aBoneIds.x] * aBoneWeights.x
         + uBones[aBoneIds.y] * aBoneWeights.y
         + uBones[aBoneIds.z] * aBoneWeights.z
         + uBones[aBoneIds.w] * aBoneWeights.w;
}

void main() {
    // La iluminación compara posiciones y normales en espacio mundial.
    mat4 worldDeformation = uModel * skinMatrix();
    vec4 worldPosition = worldDeformation * vec4(aPosition, 1.0);
    vPosition = worldPosition.xyz;

    // La inversa transpuesta mantiene la normal perpendicular a la superficie
    // incluso con escalas no uniformes; se normaliza después de interpolarla.
    mat3 deformationBasis = mat3(worldDeformation);
    vNormal = abs(determinant(deformationBasis)) > 1e-10
        ? transpose(inverse(deformationBasis)) * aNormal
        : aNormal;
    vTangent = vec4(
        deformationBasis * aTangent.xyz,
        aTangent.w * (determinant(deformationBasis) < 0 ? -1.0 : 1.0));

    vUV = aUV;

    // Conserva las coordenadas homogéneas de luz; la división por w se hace en lit.frag.
    vDirectionalPosition = uDirectionalSpace * worldPosition;
    for (int i = 0; i < MAX_SPOT_LIGHTS; ++i) {
        vSpotPosition[i] = uSpotSpace[i] * worldPosition;
    }

    gl_Position = uProjection * uView * worldPosition;
}
