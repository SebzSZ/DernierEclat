#version 330 core

in vec3 vPosition;
in vec3 vNormal;
in vec2 vUV;
in vec4 vLightPosition;

out vec4 fragmentColor;

uniform vec3 uColor;
uniform vec2 uTiling;
uniform sampler2D uAlbedo;
uniform bool uHasTexture;
uniform vec3 uViewPosition;
uniform float uSpecular;
uniform float uShininess;
uniform bool uHasLight;
uniform vec3 uLightDirection;
uniform vec3 uLightColor;
uniform float uLightIntensity;
uniform float uAmbient;
uniform sampler2D uShadowMap;
uniform bool uFiltered;
uniform float uMinimumBias;
uniform float uSlopeBias;

// ==============================
// Conversión de colores sRGB y lineales
// ==============================
vec3 toLinear(vec3 color) {
    color = clamp(color, 0.0, 1.0);
    return mix(pow((color + 0.055) / 1.055, vec3(2.4)), color / 12.92,
               lessThanEqual(color, vec3(0.04045)));
}
vec3 toSRGB(vec3 color) {
    color = max(color, vec3(0.0));
    return mix(1.055 * pow(color, vec3(1.0 / 2.4)) - 0.055, color * 12.92,
               lessThanEqual(color, vec3(0.0031308)));
}

// ==============================
// Comparación de profundidad y PCF opcional
// ==============================
float shadowAmount(vec3 normal, vec3 towardLight) {
    vec3 projected = vLightPosition.xyz / vLightPosition.w;
    projected = projected * 0.5 + 0.5;
    if (any(lessThan(projected, vec3(0.0))) || any(greaterThan(projected, vec3(1.0))))
        return 0.0;
    float bias = max(uMinimumBias, uSlopeBias * (1.0 - max(dot(normal, towardLight), 0.0)));
    float depth = projected.z - bias;
    if (!uFiltered) return depth > texture(uShadowMap, projected.xy).r ? 1.0 : 0.0;
    vec2 texel = 1.0 / vec2(textureSize(uShadowMap, 0));
    float shadow = 0.0;
    for (int x = -1; x <= 1; ++x)
        for (int y = -1; y <= 1; ++y)
            shadow += depth > texture(uShadowMap, projected.xy + vec2(x, y) * texel).r ? 1.0 : 0.0;
    return shadow / 9.0;
}

// ==============================
// Luz direccional Blinn-Phong, siempre opaca
// ==============================
void main() {
    vec3 albedo = toLinear(uColor);
    if (uHasTexture) albedo *= texture(uAlbedo, vUV * uTiling).rgb;
    vec3 normal = normalize(vNormal);
    vec3 result = albedo * uAmbient;
    if (uHasLight) {
        vec3 towardLight = normalize(-uLightDirection);
        float diffuse = max(dot(normal, towardLight), 0.0);
        vec3 viewDelta = uViewPosition - vPosition;
        vec3 towardView = viewDelta / max(length(viewDelta), 0.00001);
        vec3 halfSum = towardLight + towardView;
        vec3 halfway = halfSum / max(length(halfSum), 0.00001);
        float specular = diffuse > 0.0
            ? uSpecular * pow(max(dot(normal, halfway), 0.0), uShininess) : 0.0;
        float visibility = 1.0 - shadowAmount(normal, towardLight);
        result += visibility * toLinear(uLightColor) * uLightIntensity *
                  (albedo * diffuse + vec3(specular));
    }
    fragmentColor = vec4(toSRGB(result), 1.0);
}
