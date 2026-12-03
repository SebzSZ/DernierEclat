#version 330 core

// ==============================
// Entradas y parámetros
// ==============================
in vec3 vPosition;
in vec3 vNormal;
in vec2 vUV;
in vec4 vDirectionalPosition;
in vec4 vSpotPosition[MAX_SPOT_LIGHTS];
out vec4 fragmentColor;

uniform vec3 uColor;
uniform vec2 uTiling;
uniform sampler2D uAlbedo;
uniform bool uHasTexture;
uniform vec3 uViewPosition;
uniform float uSpecular;
uniform float uShininess;
uniform float uAmbient;
uniform bool uFiltered;

uniform bool uDirectionalEnabled;
uniform bool uDirectionalShadows;
uniform sampler2D uDirectionalMap;
uniform vec3 uDirectionalDirection;
uniform vec3 uDirectionalColor;
uniform float uDirectionalIntensity;
uniform float uDirectionalMinimumBias;
uniform float uDirectionalSlopeBias;

struct PointLightData {
    vec3 position;
    vec3 color;
    float intensity;
    float range;
    bool shadows;
    float minimumBias;
    float slopeBias;
};

struct SpotLightData {
    vec3 position;
    vec3 direction;
    vec3 color;
    float intensity;
    float range;
    float innerCos;
    float outerCos;
    bool shadows;
    float minimumBias;
    float slopeBias;
};

uniform int uPointCount;
uniform int uSpotCount;
uniform PointLightData uPoints[MAX_POINT_LIGHTS];
uniform SpotLightData uSpots[MAX_SPOT_LIGHTS];

uniform samplerCube uPointMaps[MAX_POINT_LIGHTS];
uniform sampler2D uSpotMaps[MAX_SPOT_LIGHTS];

// Los colores uniformes se interpretan como sRGB y se convierten antes de iluminar.
vec3 toLinear(vec3 color) {
    color = max(color, vec3(0.0));
    return mix(
        pow((color + 0.055) / 1.055, vec3(2.4)),
        color / 12.92,
        lessThanEqual(color, vec3(0.04045)));
}

// ==============================
// Acceso a mapas de sombras por índice
// ==============================
// GLSL 330 requiere seleccionar los samplers del arreglo con índices constantes.
float spotDepth(int index, vec2 uv) {
    switch (index) {
        case 0: return texture(uSpotMaps[0], uv).r;
#if MAX_SPOT_LIGHTS > 1
        case 1: return texture(uSpotMaps[1], uv).r;
#endif
#if MAX_SPOT_LIGHTS > 2
        case 2: return texture(uSpotMaps[2], uv).r;
#endif
#if MAX_SPOT_LIGHTS > 3
        case 3: return texture(uSpotMaps[3], uv).r;
#endif
#if MAX_SPOT_LIGHTS > 4
        case 4: return texture(uSpotMaps[4], uv).r;
#endif
#if MAX_SPOT_LIGHTS > 5
        case 5: return texture(uSpotMaps[5], uv).r;
#endif
#if MAX_SPOT_LIGHTS > 6
        case 6: return texture(uSpotMaps[6], uv).r;
#endif
#if MAX_SPOT_LIGHTS > 7
        case 7: return texture(uSpotMaps[7], uv).r;
#endif
        default: return 1.0;
    }
}

float pointDepth(int index, vec3 direction) {
    switch (index) {
        case 0: return textureLod(uPointMaps[0], direction, 0.0).r;
#if MAX_POINT_LIGHTS > 1
        case 1: return textureLod(uPointMaps[1], direction, 0.0).r;
#endif
#if MAX_POINT_LIGHTS > 2
        case 2: return textureLod(uPointMaps[2], direction, 0.0).r;
#endif
#if MAX_POINT_LIGHTS > 3
        case 3: return textureLod(uPointMaps[3], direction, 0.0).r;
#endif
#if MAX_POINT_LIGHTS > 4
        case 4: return textureLod(uPointMaps[4], direction, 0.0).r;
#endif
#if MAX_POINT_LIGHTS > 5
        case 5: return textureLod(uPointMaps[5], direction, 0.0).r;
#endif
#if MAX_POINT_LIGHTS > 6
        case 6: return textureLod(uPointMaps[6], direction, 0.0).r;
#endif
#if MAX_POINT_LIGHTS > 7
        case 7: return textureLod(uPointMaps[7], direction, 0.0).r;
#endif
        default: return 1.0;
    }
}

// ==============================
// Evaluación de sombras
// ==============================
// Ambas funciones devuelven oclusión: 0 sin sombra, 1 completamente sombreado.
// Esta comparación usa profundidad proyectada, ortográfica o perspectiva.
float projectedShadow(
    sampler2D map,
    vec4 lightPosition,
    vec3 normal,
    vec3 towardLight,
    float minimumBias,
    float slopeBias) {

    if (lightPosition.w <= 0.0) return 0.0;

    // Divide por w y convierte de coordenadas normalizadas [-1, 1] a [0, 1].
    // Fuera del volumen cubierto por el mapa se considera que no hay sombra.
    vec3 projected = lightPosition.xyz / lightPosition.w * 0.5 + 0.5;
    if (any(lessThan(projected, vec3(0.0))) ||
        any(greaterThan(projected, vec3(1.0)))) {
        return 0.0;
    }

    vec2 size = max(vec2(textureSize(map, 0)), vec2(1.0));

    // Ajusta el bias respecto a una resolución de referencia de 1024.
    // El factor 1.75 compensa el filtrado; es un ajuste del algoritmo.
    float resolutionScale = 1024.0 / min(size.x, size.y);
    float filterScale = uFiltered ? 1.75 : 1.0;
    float bias = max(
        minimumBias,
        slopeBias * (1.0 - max(dot(normal, towardLight), 0.0)))
        * resolutionScale * filterScale;

    // Resta bias al receptor para reducir el autosombreado.
    float depth = projected.z - bias;
    if (!uFiltered) {
        return depth > texture(map, projected.xy).r ? 1.0 : 0.0;
    }

    // PCF promedia nueve comparaciones de visibilidad, no nueve profundidades.
    vec2 texel = 1.0 / size;
    float shadow = 0.0;
    for (int x = -1; x <= 1; ++x) {
        for (int y = -1; y <= 1; ++y) {
            shadow += depth > texture(
                map, projected.xy + vec2(x, y) * texel).r ? 1.0 : 0.0;
        }
    }
    return shadow / 9.0;
}

float spotShadowForIndex(
    int index,
    vec4 lightPosition,
    vec3 normal,
    vec3 towardLight) {

    if (lightPosition.w <= 0.0) return 0.0;

    vec3 projected = lightPosition.xyz / lightPosition.w * 0.5 + 0.5;
    if (any(lessThan(projected, vec3(0.0))) ||
        any(greaterThan(projected, vec3(1.0)))) {
        return 0.0;
    }

    vec2 size = max(vec2(textureSize(uSpotMaps[0], 0)), vec2(1.0));
    float resolutionScale = 1024.0 / min(size.x, size.y);
    float filterScale = uFiltered ? 1.75 : 1.0;

    SpotLightData light = uSpots[index];
    float bias = max(
        light.minimumBias,
        light.slopeBias * (1.0 - max(dot(normal, towardLight), 0.0)))
        * resolutionScale * filterScale;

    float depth = projected.z - bias;
    if (!uFiltered) {
        return depth > spotDepth(index, projected.xy) ? 1.0 : 0.0;
    }

    vec2 texel = 1.0 / size;
    float shadow = 0.0;
    for (int x = -1; x <= 1; ++x) {
        for (int y = -1; y <= 1; ++y) {
            vec2 uv = projected.xy + vec2(x, y) * texel;
            shadow += depth > spotDepth(index, uv) ? 1.0 : 0.0;
        }
    }
    return shadow / 9.0;
}

// La sombra puntual compara distancias radiales y bias en unidades del mundo.
float pointShadowForIndex(
    int index,
    vec3 fromLight,
    vec3 normal,
    vec3 towardLight,
    float distanceToLight) {

    PointLightData light = uPoints[index];
    float size = max(float(textureSize(uPointMaps[0], 0).x), 1.0);

    // Mantiene la misma referencia de resolución y compensación de filtro que el mapa 2D.
    float resolutionScale = 1024.0 / size;
    float filterScale = uFiltered ? 1.75 : 1.0;
    float bias = max(
        light.minimumBias,
        light.slopeBias * (1.0 - max(dot(normal, towardLight), 0.0)))
        * resolutionScale * filterScale;

    float depth = distanceToLight - bias;

    // Multiplicar la muestra por el alcance recupera la distancia en unidades del mundo.
    if (!uFiltered) {
        return depth > pointDepth(index, fromLight) * light.range ? 1.0 : 0.0;
    }

    // Muestrea un plano tangente alrededor de la dirección; el sampler elige la cara.
    // El eje alternativo evita un producto cruzado degenerado cerca de los polos.
    vec3 direction = fromLight / distanceToLight;
    vec3 axis = abs(direction.y) < 0.99
        ? vec3(0, 1, 0)
        : vec3(1, 0, 0);
    vec3 tangent = normalize(cross(direction, axis));
    vec3 bitangent = cross(direction, tangent);

    // Aproxima un paso angular por texel; no es un desplazamiento UV exacto.
    float angularStep = 2.0 / size;
    float shadow = 0.0;

    for (int x = -1; x <= 1; ++x) {
        for (int y = -1; y <= 1; ++y) {
            vec3 sampleDirection =
                direction + angularStep *
                (float(x) * tangent + float(y) * bitangent);
            float closest = pointDepth(index, sampleDirection) * light.range;
            shadow += depth > closest ? 1.0 : 0.0;
        }
    }
    return shadow / 9.0;
}

// ==============================
// Evaluación de iluminación
// ==============================
// Combina caída por distancia con una transición suave a cero en el alcance.
float attenuation(float distanceToLight, float range) {
    float ratio = distanceToLight / range;
    float fade = max(1.0 - ratio * ratio, 0.0);
    return fade * fade / (1.0 + distanceToLight * distanceToLight);
}

// Contribución Blinn-Phong directa; el ambiente se añade una sola vez en main().
vec3 directLight(
    vec3 albedo,
    vec3 normal,
    vec3 towardView,
    vec3 towardLight,
    vec3 color,
    float strength,
    float shadow) {

    float diffuse = max(dot(normal, towardLight), 0.0);
    vec3 halfSum = towardLight + towardView;

    // Protege la normalización cuando vista y luz tienen direcciones opuestas.
    vec3 halfway = halfSum / max(length(halfSum), 0.00001);

    // Suprime reflejos especulares si la superficie no mira hacia la luz.
    float specular = diffuse > 0.0
        ? uSpecular * pow(max(dot(normal, halfway), 0.0), uShininess)
        : 0.0;

    return (1.0 - shadow) * toLinear(color) * strength
        * (albedo * diffuse + vec3(specular));
}

void main() {
    vec3 albedo = toLinear(uColor);

    // Las texturas sRGB se decodifican al muestrearlas; el albedo debe ser lineal.
    if (uHasTexture) {
        albedo *= texture(uAlbedo, vUV * uTiling).rgb;
    }

    vec3 normal = normalize(vNormal);
    vec3 viewDelta = uViewPosition - vPosition;
    vec3 towardView = viewDelta / max(length(viewDelta), 0.00001);
    vec3 result = albedo * uAmbient;

    if (uDirectionalEnabled) {
        // Invierte la dirección de los rayos para apuntar desde la superficie hacia la luz.
        vec3 towardLight = normalize(-uDirectionalDirection);
        float shadow = uDirectionalShadows
            ? projectedShadow(
                uDirectionalMap,
                vDirectionalPosition,
                normal,
                towardLight,
                uDirectionalMinimumBias,
                uDirectionalSlopeBias)
            : 0.0;

        result += directLight(
            albedo,
            normal,
            towardView,
            towardLight,
            uDirectionalColor,
            uDirectionalIntensity,
            shadow);
    }

    for (int i = 0; i < uPointCount; ++i) {
        PointLightData light = uPoints[i];
        vec3 fromLight = vPosition - light.position;
        float distanceToLight = length(fromLight);

        if (distanceToLight > 0.00001 && distanceToLight < light.range) {
            vec3 towardLight = -fromLight / distanceToLight;
            float shadow = light.shadows
                ? pointShadowForIndex(
                    i, fromLight, normal, towardLight, distanceToLight)
                : 0.0;

            result += directLight(
                albedo,
                normal,
                towardView,
                towardLight,
                light.color,
                light.intensity * attenuation(distanceToLight, light.range),
                shadow);
        }
    }

    for (int i = 0; i < uSpotCount; ++i) {
        SpotLightData light = uSpots[i];
        vec3 fromLight = vPosition - light.position;
        float distanceToLight = length(fromLight);

        if (distanceToLight > 0.00001 && distanceToLight < light.range) {
            vec3 towardLight = -fromLight / distanceToLight;

            // El coseno exterior es menor que el interior: ese es el orden de smoothstep.
            float cone = smoothstep(
                light.outerCos,
                light.innerCos,
                dot(-towardLight, normalize(light.direction)));

            if (cone > 0.0) {
                float shadow = light.shadows
                    ? spotShadowForIndex(
                        i, vSpotPosition[i], normal, towardLight)
                    : 0.0;

                result += directLight(
                    albedo,
                    normal,
                    towardView,
                    towardLight,
                    light.color,
                    cone * light.intensity *
                        attenuation(distanceToLight, light.range),
                    shadow);
            }
        }
    }

    // Compresión tonal de Reinhard por canal antes de la conversión de salida a sRGB.
    // El material permanece opaco: no se utiliza el alfa de la textura.
    result = result / (result + vec3(1.0));
    fragmentColor = vec4(result, 1.0);
}