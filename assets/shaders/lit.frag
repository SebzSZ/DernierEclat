#version 330 core

in vec3 vPosition;
in vec3 vNormal;
in vec2 vUV;
in vec4 vDirectionalPosition;
in vec4 vSpotPosition[MAX_SPOT_LIGHTS];
in vec4 vTangent;

out vec4 fragmentColor;

uniform sampler2D uNormalMap;
uniform sampler2D uHeightMap;
uniform sampler2D uOcclusionMap;
uniform sampler2D uSpecularMap;
uniform bool uFlipNormalY;
uniform bool uHasNormal;
uniform bool uHasHeight;
uniform bool uHasOcclusion;
uniform bool uHasSpecular;
uniform float uNormalStrength;
uniform float uHeightScale;
uniform float uOcclusionStrength;
uniform vec3 uSpecularColor;
uniform vec3 uColor;
uniform vec2 uTiling;
uniform sampler2D uAlbedo;
uniform bool uHasTexture;
uniform bool uAlphaMask;
uniform float uAlphaCutoff;
uniform vec3 uViewPosition;
uniform float uSpecular;
uniform float uShininess;
uniform float uAmbient;
uniform bool uFiltered;
uniform float uShadowResolution;
uniform bool uHasUV;

uniform bool uDirectionalEnabled;
uniform bool uDirectionalShadows;
uniform sampler2D uDirectionalMap;
uniform vec3 uDirectionalDirection;
uniform vec3 uDirectionalColor;
uniform float uDirectionalIntensity;
uniform float uDirectionalMinimumBias;
uniform float uDirectionalSlopeBias;

uniform bool uAlphaBlend;
uniform bool uHasOpacityMap;
uniform float uOpacity;
uniform sampler2D uOpacityMap;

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

vec3 materialSpecular;
vec2 directionalGradient;
vec2 spotGradient[MAX_SPOT_LIGHTS];
vec3 geometricNormal;

float surfaceOpacity(vec2 uv, vec2 dx, vec2 dy) {
    float opacity = uOpacity;

    if (uHasTexture)
        opacity *= textureGrad(uAlbedo, uv, dx, dy).a;
    if (uHasOpacityMap)
        opacity *= textureGrad(uOpacityMap, uv, dx, dy).r;

    return opacity;
}

// Los colores uniformes se interpretan como sRGB y se convierten antes de iluminar.
vec3 toLinear(vec3 color) {
    color = max(color, vec3(0.0));
    return mix(
        pow((color + 0.055) / 1.055, vec3(2.4)),
        color / 12.92,
        lessThanEqual(color, vec3(0.04045)));
}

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

// Estas funciones devuelven oclusión: 0 sin sombra, 1 completamente sombreado.
// La comparación usa profundidad proyectada, ortográfica o perspectiva.
// Gradientes calculados ANTES de discard y de ramas dependientes del fragmento.
// dz/du y dz/dv sobre el plano del triángulo receptor en el mapa de sombras.
vec2 receiverGradient(vec4 lightPosition) {
    float w = lightPosition.w;
    vec3 projectedPosition =
        lightPosition.xyz / (abs(w) > 1e-6 ? w : 1e-6) * 0.5 + 0.5;
    vec3 positionDx = dFdx(projectedPosition);
    vec3 positionDy = dFdy(projectedPosition);
    float determinant =
        positionDx.x * positionDy.y - positionDx.y * positionDy.x;

    if (abs(determinant) < 1e-12)
        return vec2(0);

    return vec2(
        positionDy.y * positionDx.z - positionDx.y * positionDy.z,
        positionDx.x * positionDy.z - positionDy.x * positionDx.z
    ) / determinant;
}

bool outsideMap(vec2 uv) {
    return any(lessThan(uv, vec2(0)))
        || any(greaterThanEqual(uv, vec2(1)));
}

float receiverDepth(vec3 projectedPosition, vec2 sampledUV, vec2 gradient, float bias) {
    return projectedPosition.z
        + dot(gradient, sampledUV - projectedPosition.xy)
        - bias;
}

float projectedShadow(
    sampler2D map,
    vec4 lightPosition,
    vec3 normal,
    vec3 towardLight,
    float minimumBias,
    float slopeBias) {
    if (lightPosition.w <= 0)
        return 0;

    vec3 projectedPosition =
        lightPosition.xyz / lightPosition.w * 0.5 + 0.5;
    if (outsideMap(projectedPosition.xy)
        || projectedPosition.z < 0
        || projectedPosition.z > 1)
        return 0;

    vec2 mapSize = vec2(textureSize(map, 0));
    float bias = max(
        minimumBias,
        slopeBias * (1.0 - abs(dot(normal, towardLight))));
    int radius = uFiltered ? 1 : 0;
    float sum = 0;

    for (int y = -1; y <= 1; y++) {
        for (int x = -1; x <= 1; x++) {
            if (abs(x) > radius || abs(y) > radius)
                continue;

            vec2 uv = projectedPosition.xy + vec2(x, y) / mapSize;
            if (outsideMap(uv))
                continue;

            // GL_NEAREST almacena la profundidad en el CENTRO del texel.
            vec2 texelCenter =
                (floor(uv * mapSize) + 0.5) / mapSize;
            sum += receiverDepth(
                projectedPosition,
                texelCenter,
                directionalGradient,
                bias) > texture(map, texelCenter).r
                ? 1.0
                : 0.0;
        }
    }
    return sum / (uFiltered ? 9.0 : 1.0);
}

float spotShadowForIndex(
    int index, vec4 lightPosition, vec3 normal, vec3 towardLight) {
    if (lightPosition.w <= 0)
        return 0;

    vec3 projectedPosition =
        lightPosition.xyz / lightPosition.w * 0.5 + 0.5;
    if (outsideMap(projectedPosition.xy)
        || projectedPosition.z < 0
        || projectedPosition.z > 1)
        return 0;

    vec2 mapSize = vec2(uShadowResolution);
    SpotLightData light = uSpots[index];
    float bias = max(
        light.minimumBias,
        light.slopeBias * (1.0 - abs(dot(normal, towardLight))));
    int radius = uFiltered ? 1 : 0;
    float sum = 0;

    for (int y = -1; y <= 1; y++) {
        for (int x = -1; x <= 1; x++) {
            if (abs(x) > radius || abs(y) > radius)
                continue;

            vec2 uv = projectedPosition.xy + vec2(x, y) / mapSize;
            if (outsideMap(uv))
                continue;

            vec2 texelCenter =
                (floor(uv * mapSize) + 0.5) / mapSize;
            sum += receiverDepth(
                projectedPosition,
                texelCenter,
                spotGradient[index],
                bias) > spotDepth(index, texelCenter)
                ? 1.0
                : 0.0;
        }
    }
    return sum / (uFiltered ? 9.0 : 1.0);
}

// Dirección hacia el centro del texel elegido por GL_NEAREST en un cubemap.
// Convención de caras de OpenGL, tabla 3.18 de la especificación 3.3.
vec3 cubeTexelCenter(vec3 direction, float size) {
    vec3 absoluteDirection = abs(direction);
    vec2 faceCoordinates;
    int face;

    if (absoluteDirection.x >= absoluteDirection.y
        && absoluteDirection.x >= absoluteDirection.z) {
        face = direction.x >= 0 ? 0 : 1;
        faceCoordinates = vec2(
            direction.x >= 0 ? -direction.z : direction.z,
            -direction.y) / absoluteDirection.x;
    } else if (absoluteDirection.y >= absoluteDirection.z) {
        face = direction.y >= 0 ? 2 : 3;
        faceCoordinates = vec2(
            direction.x,
            direction.y >= 0 ? direction.z : -direction.z
        ) / absoluteDirection.y;
    } else {
        face = direction.z >= 0 ? 4 : 5;
        faceCoordinates = vec2(
            direction.z >= 0 ? direction.x : -direction.x,
            -direction.y) / absoluteDirection.z;
    }

    vec2 texel = clamp(
        floor((faceCoordinates * 0.5 + 0.5) * size),
        vec2(0),
        vec2(size - 1));
    faceCoordinates =
        2.0 * (texel + 0.5) / size - 1.0;

    vec3 texelDirection;
    if (face == 0)
        texelDirection = vec3(1, -faceCoordinates.y, -faceCoordinates.x);
    else if (face == 1)
        texelDirection = vec3(-1, -faceCoordinates.y, faceCoordinates.x);
    else if (face == 2)
        texelDirection = vec3(faceCoordinates.x, 1, faceCoordinates.y);
    else if (face == 3)
        texelDirection = vec3(faceCoordinates.x, -1, -faceCoordinates.y);
    else if (face == 4)
        texelDirection = vec3(faceCoordinates.x, -faceCoordinates.y, 1);
    else
        texelDirection = vec3(-faceCoordinates.x, -faceCoordinates.y, -1);

    return normalize(texelDirection);
}
float pointShadowForIndex(
    int index,
    vec3 fromLight,
    vec3 normal,
    vec3 towardLight,
    float distanceToLight) {
    PointLightData light = uPoints[index];
    float size = uShadowResolution;
    vec3 direction = fromLight / distanceToLight;
    vec3 axis = abs(direction.y) < 0.99 ? vec3(0,1,0) : vec3(1,0,0);
    vec3 tangent = normalize(cross(direction, axis));
    vec3 bitangent = cross(direction, tangent);
    float planeDistance = dot(normal, fromLight);
    float bias = max(
        light.minimumBias,
        light.slopeBias * (1.0 - abs(dot(normal, towardLight))));
    int radius = uFiltered ? 1 : 0;
    float sum = 0;

    for (int y = -1; y <= 1; y++) {
        for (int x = -1; x <= 1; x++) {
            if (abs(x) > radius || abs(y) > radius)
                continue;

            vec3 texelDirection = cubeTexelCenter(
                direction + 2.0 / size
                    * (float(x) * tangent + float(y) * bitangent),
                size);
            float normalProjection = dot(normal, texelDirection);
            // Intersección rayo/plano: profundidad del mismo receptor en ese texel.
            float expected = distanceToLight;
            if (abs(normalProjection) > 1e-5) {
                float planeDepth = planeDistance / normalProjection;
                if (planeDepth > 0)
                    expected = planeDepth;
            }
            float closest = pointDepth(index, texelDirection) * light.range;
            sum += expected - bias > closest ? 1.0 : 0.0;
        }
    }
    return sum / (uFiltered ? 9.0 : 1.0);
}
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
        * (albedo * diffuse + materialSpecular * specular);
}

// Parallax occlusion mapping. Blanco=alto, negro=profundo; repetición de UV.
// No modifica geometría, silueta ni mapas de sombras.
vec2 parallaxUV(
    vec2 uv,
    vec3 viewDirectionTS,
    vec2 uvDx,
    vec2 uvDy) {
    if (!uHasUV
        || !uHasHeight
        || uHeightScale <= 0.0
        || viewDirectionTS.z <= 0.05)
        return uv;

    float layerCount =
        mix(64.0, 24.0, clamp(abs(viewDirectionTS.z), 0.0, 1.0));
    float layerDepthStep = 1.0 / layerCount;
    vec2 uvDepthStep =
        viewDirectionTS.xy / max(viewDirectionTS.z, 0.1)
        * uHeightScale / layerCount;
    vec2 currentUV = uv;
    float currentDepth = 0.0;
    float mapDepth =
        1.0 - textureGrad(uHeightMap, currentUV, uvDx, uvDy).r;

    for (int i = 0; i < 64; ++i) {
        if (currentDepth >= mapDepth)
            break;

        currentUV -= uvDepthStep;
        currentDepth += layerDepthStep;
        mapDepth =
            1.0 - textureGrad(uHeightMap, currentUV, uvDx, uvDy).r;
    }

    vec2 previousUV = currentUV + uvDepthStep;
    float afterHeight = mapDepth - currentDepth;
    float beforeHeight =
        1.0
        - textureGrad(uHeightMap, previousUV, uvDx, uvDy).r
        - currentDepth
        + layerDepthStep;
    float heightDifference = afterHeight - beforeHeight;
    float weight = abs(heightDifference) > 0.000001
        ? clamp(afterHeight / heightDifference, 0.0, 1.0)
        : 0.0;

    return mix(currentUV, previousUV, weight);
}

void main() {
    // Antes de cualquier retorno/discard dependiente del fragmento, incluido POM.
    vec2 baseUV = vUV * uTiling;
    vec2 uvDx = dFdx(baseUV);
    vec2 uvDy = dFdy(baseUV);

    // Derivadas de geometría, no normales suavizadas ni normal map.
    vec3 face = cross(dFdx(vPosition), dFdy(vPosition));
    geometricNormal = dot(face, face) > 1e-20
        ? normalize(face)
        : normalize(vNormal);
    directionalGradient = receiverGradient(vDirectionalPosition);
    for (int i = 0; i < MAX_SPOT_LIGHTS; i++) {
        spotGradient[i] = receiverGradient(vSpotPosition[i]);
    }

    vec3 normal = normalize(vNormal);
    // Las derivadas de posición orientan la cara hacia el lado visible, sin depender
    // del winding. Alinear la normal suavizada conserva la doble cara también con
    // reflexiones y skinning. Un triángulo degenerado no define esta orientación.
    if (dot(normal, face) < 0.0)
        normal = -normal;

    vec3 tangent = vTangent.xyz - normal * dot(normal, vTangent.xyz);
    if (dot(tangent, tangent) < 0.000001)
        tangent = cross(
            abs(normal.y) < 0.99 ? vec3(0,1,0) : vec3(1,0,0),
            normal);
    tangent = normalize(tangent);

    mat3 tbn = mat3(
        tangent,
        cross(normal, tangent) * (vTangent.w < 0 ? -1.0 : 1.0),
        normal);
    vec3 viewDelta = uViewPosition - vPosition;
    vec3 towardView = viewDelta / max(length(viewDelta), 0.00001);
    vec2 uv = parallaxUV(
        baseUV,
        transpose(tbn) * towardView,
        uvDx,
        uvDy);

    // El POM ya terminó para todos los fragmentos. Captura también los gradientes
    // desplazados antes del recorte para los mapas de material muestreados después.
    vec2 detailDx = dFdx(uv);
    vec2 detailDy = dFdy(uv);
    vec3 albedo = toLinear(uColor);

    // El recorte usa UV base: coincide con las sombras, sin depender del parallax de cámara.
    if (uAlphaMask && surfaceOpacity(baseUV, uvDx, uvDy) < uAlphaCutoff)
        discard;

    if (uHasUV && uHasTexture) {
        albedo *= textureGrad(uAlbedo, uv, detailDx, detailDy).rgb;
    }

    if (uHasUV && uHasNormal) {
        vec3 mappedNormal =
            textureGrad(uNormalMap, uv, detailDx, detailDy).xyz
            * 2.0 - 1.0;
        mappedNormal.xy *= uNormalStrength;

        if (uFlipNormalY)
            mappedNormal.y = -mappedNormal.y;
        if (dot(mappedNormal, mappedNormal) > 0.000001)
            normal = normalize(tbn * normalize(mappedNormal));
    }

    materialSpecular = toLinear(uSpecularColor);
    if (uHasUV && uHasSpecular) {
        materialSpecular *= textureGrad(uSpecularMap, uv, detailDx, detailDy).rgb;
    }

    float ao = uHasUV && uHasOcclusion
        ? mix(
            1.0,
            textureGrad(uOcclusionMap, uv, detailDx, detailDy).r,
            uOcclusionStrength)
        : 1.0;
    vec3 result = albedo * uAmbient * ao;

    if (uDirectionalEnabled) {
        // Invierte la dirección de los rayos para apuntar desde la superficie hacia la luz.
        vec3 towardLight = normalize(-uDirectionalDirection);
        float shadow = uDirectionalShadows
            ? projectedShadow(
                uDirectionalMap,
                vDirectionalPosition,
                geometricNormal,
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
                    i, fromLight, geometricNormal, towardLight, distanceToLight)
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
                        i, vSpotPosition[i], geometricNormal, towardLight)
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
    // Opaque y Mask escriben profundidad; Mask ya descartó los texeles transparentes.
    result = result / (result + vec3(1.0));
    float outputAlpha = 1.0;
    if (uAlphaBlend) {
        outputAlpha = surfaceOpacity(uv, detailDx, detailDy);
    }
    fragmentColor = vec4(result, outputAlpha);
}
