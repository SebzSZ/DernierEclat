#version 330 core

uniform vec3 uColor;
out vec4 fragmentColor;

// Los colores uniformes sRGB se convierten al espacio lineal de la pasada final.
vec3 toLinear(vec3 color) {
    color = max(color, vec3(0.0));
    return mix(pow((color + 0.055) / 1.055, vec3(2.4)), color / 12.92,
               lessThanEqual(color, vec3(0.04045)));
}

// Unlit omite iluminación y compresión tonal, pero conserva la salida lineal
// que el framebuffer convierte a sRGB. La salida siempre es opaca.
void main() {
    fragmentColor = vec4(toLinear(uColor), 1.0);
}