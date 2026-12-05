#version 330 core

layout (location = 0) in vec3 aPosition;
layout (location = 2) in vec2 aUV;
out vec2 vUV;

uniform mat4 uModel;
uniform mat4 uLightSpace;

out vec3 vWorldPosition;

// La posición mundial permite calcular distancia radial; uLightSpace corresponde a la cara actual.

layout(location=4) in ivec4 aBoneIds;
layout(location=5) in vec4 aBoneWeights;
layout(std140) uniform SkinPalette { mat4 uBones[MAX_SKIN_BONES]; };
uniform bool uSkinned;
mat4 skinMatrix() {
    if (!uSkinned || dot(aBoneWeights,vec4(1))<0.00001) return mat4(1);
    return uBones[aBoneIds.x]*aBoneWeights.x + uBones[aBoneIds.y]*aBoneWeights.y
         + uBones[aBoneIds.z]*aBoneWeights.z + uBones[aBoneIds.w]*aBoneWeights.w;
}

void main() {
    vUV = aUV;
    vec4 world = uModel * skinMatrix() * vec4(aPosition, 1.0);
    vWorldPosition = world.xyz;
    gl_Position = uLightSpace * world;
}
