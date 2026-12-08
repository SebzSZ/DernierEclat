#version 330 core

in vec2 vUV;
out vec4 FragColor;

uniform sampler2D uTexture;
uniform vec3 uColor;
uniform float uAlpha;

void main() {
    FragColor = texture(uTexture, vUV) * vec4(uColor, uAlpha);
}
