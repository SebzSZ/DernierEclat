#version 330 core
in vec2 vUV;
uniform sampler2D uAlbedo;
uniform bool uHasTexture;
uniform vec2 uTiling;
uniform bool uAlphaMask;
uniform float uAlphaCutoff;
void alphaTest() {
    if (uAlphaMask && uHasTexture && texture(uAlbedo,vUV*uTiling).a<uAlphaCutoff)
        discard;
}

void main() { alphaTest(); }
