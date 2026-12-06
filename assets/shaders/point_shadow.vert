#version 330 core

layout (location = 0) in vec3 aPosition;
layout (location = 2) in vec2 aUV;
layout (location = 4) in ivec4 aBoneIds;
layout (location = 5) in vec4 aBoneWeights;

out vec2 vUV;
uniform mat4 uModel;
uniform mat4 uLightSpace;
out vec3 vWorldPosition;
layout(std140) uniform SkinPalette { mat4 uBones[MAX_SKIN_BONES]; };
uniform bool uSkinned;

// La posición mundial permite calcular distancia radial; uLightSpace corresponde a la cara actual.
mat4 skinMatrix() {
    if (!uSkinned || dot(aBoneWeights, vec4(1)) < 0.00001)
        return mat4(1);

    return uBones[aBoneIds.x] * aBoneWeights.x
         + uBones[aBoneIds.y] * aBoneWeights.y
         + uBones[aBoneIds.z] * aBoneWeights.z
         + uBones[aBoneIds.w] * aBoneWeights.w;
}

void main() {
    vUV = aUV;
    vec4 worldPosition =
        uModel * skinMatrix() * vec4(aPosition, 1.0);

    vWorldPosition = worldPosition.xyz;
    gl_Position = uLightSpace * worldPosition;
}
