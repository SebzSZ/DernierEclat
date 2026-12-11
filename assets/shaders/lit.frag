#version 330 core

in vec3 vPosition;
in vec3 vNormal;
in vec2 vUV;
in vec4 vDirectionalPosition;
in vec4 vSpotPosition[MAX_SPOT_LIGHTS];
in vec4 vTangent;

out vec4 fragmentColor;

#ifndef TERRAIN_SURFACE
uniform sampler2D uNormalMap;
#endif
#ifndef TERRAIN_SURFACE
uniform sampler2D uHeightMap;
#endif
#ifndef TERRAIN_SURFACE
uniform sampler2D uOcclusionMap;
#endif
#ifndef TERRAIN_SURFACE
uniform sampler2D uSpecularMap;
#endif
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
#ifndef TERRAIN_SURFACE
uniform sampler2D uAlbedo;
#endif
uniform bool uHasTexture;
uniform bool uAlphaMask;
uniform float uAlphaCutoff;
uniform vec3 uViewPosition;
uniform bool uFogEnabled;
uniform vec3 uFogColor;
uniform float uFogDensity;
uniform float uFogGradient;

uniform float uSpecular;
uniform float uShininess;
uniform float uAmbient;
uniform bool uFiltered;
uniform float uFilterRadius;
uniform float uShadowResolution;
uniform bool uHasUV;

uniform bool uDirectionalEnabled;
uniform bool uDirectionalShadows;
uniform sampler2D uDirectionalMap;
uniform vec3 uDirectionalDirection;
uniform vec3 uDirectionalColor;
uniform float uDirectionalIntensity;
uniform float uDirectionalMinimumBias;
uniform float uDirectionalTexelBias;
uniform mat4 uDirectionalInverse;
uniform float uDirectionalWidth;
uniform mat4 uSpotInverse[MAX_SPOT_LIGHTS];

uniform bool uAlphaBlend;
uniform bool uHasOpacityMap;
uniform float uOpacity;
#ifndef TERRAIN_SURFACE
uniform sampler2D uOpacityMap;
#endif

struct PointLightData {
    vec3 position;
    vec3 color;
    float intensity;
    float range;
    bool shadows;
    float minimumBias;
    float texelBias;
};

struct SpotLightData {
    vec3 position;
    vec3 direction;
    vec3 color;
    float intensity;
    float range;
    float innerCos;
    float outerCos;
    float projectionWidth;
    bool shadows;
    float minimumBias;
    float texelBias;
};

uniform int uPointCount;
uniform int uSpotCount;
uniform PointLightData uPoints[MAX_POINT_LIGHTS];
uniform SpotLightData uSpots[MAX_SPOT_LIGHTS];

uniform samplerCube uPointMaps[MAX_POINT_LIGHTS];
uniform sampler2D uSpotMaps[MAX_SPOT_LIGHTS];

vec3 materialSpecular;
float materialShininess;
vec3 geometricNormal;

#ifndef TERRAIN_SURFACE
float surfaceOpacity(vec2 uv, vec2 dx, vec2 dy) {
    float opacity = uOpacity;

    if (uHasTexture)
        opacity *= textureGrad(uAlbedo, uv, dx, dy).a;
    if (uHasOpacityMap)
        opacity *= textureGrad(uOpacityMap, uv, dx, dy).r;

    return opacity;
}

#endif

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

// Oclusión: 0 iluminado, 1 sombreado. Tolerancias normales al plano,
// no desplazamientos radiales/proyectados que divergen a incidencia rasante.
float receiverBias(float minimumBias, float texelBias, float footprint,
                   vec3 normal, vec3 towardLight) {
    return max(minimumBias,
        texelBias * footprint * (1.0 - abs(dot(normal, towardLight))));
}

vec3 unprojectDepth(mat4 inverseSpace, vec2 uv, float depth) {
    vec4 p = inverseSpace * vec4(uv * 2.0 - 1.0, depth * 2.0 - 1.0, 1.0);
    return p.xyz / p.w;
}

float projectedComparison(mat4 inverseSpace, vec2 uv, float depth,
                          vec3 normal, vec3 towardLight, float bias) {
    // El valor de limpieza no contiene un oclusor, incluso si el plano
    // extrapolado sale del volumen de proyección.
    if (depth >= 1.0) return 0.0;
    vec3 blocker = unprojectDepth(inverseSpace, uv, depth);
    // Dos niveles D24 y margen de operaciones float; no dependen del kernel.
    vec3 adjacent = unprojectDepth(inverseSpace, uv, min(depth + 2.0 / 16777215.0, 1.0));
    float numericBias = abs(dot(normal, adjacent - blocker))
        + 8.0 * 1.1920929e-7 * max(length(blocker), length(vPosition));
    float separation = dot(normal, blocker - vPosition)
        * sign(dot(normal, towardLight));
    return separation > max(bias, numericBias) ? 1.0 : 0.0;
}

// En una proyección ortográfica la derivada mundial respecto a profundidad
// es constante. Evita reconstruir el segundo punto para cada muestra PCF.
float directionalComparison(vec2 uv, float depth, vec3 normal,
                            float orientation, float receiverLength, float bias) {
    if (depth >= 1.0) return 0.0;
    vec3 blocker = unprojectDepth(uDirectionalInverse, uv, depth);
    float depthStep = min(2.0 / 16777215.0, 1.0 - depth);
    vec3 delta = uDirectionalInverse[2].xyz * (2.0 * depthStep)
        / uDirectionalInverse[3].w;
    float numericBias = abs(dot(normal, delta))
        + 8.0 * 1.1920929e-7 * max(length(blocker), receiverLength);
    return dot(normal, blocker - vPosition) * orientation > max(bias, numericBias)
        ? 1.0 : 0.0;
}

bool outsideMap(vec2 uv) {
    return any(lessThan(uv, vec2(0)))
        || any(greaterThanEqual(uv, vec2(1)));
}

bool outsideShadowSupport(vec2 uv) {
    if (!uFiltered) return outsideMap(uv);
    // Dejar extinguir los pesos al cruzar el borde, en vez de cortar el
    // resultado del filtro cuando el centro abandona [0,1].
    float margin = uFilterRadius / 1024.0 + 1.0 / uShadowResolution;
    return any(lessThan(uv, vec2(-margin)))
        || any(greaterThanEqual(uv, vec2(1.0 + margin)));
}

// Reconstrucción bilineal (tent) de cada tap, combinada antes de leer el
// mapa: [1,2,1]/4 por eje. Cada texel compartido se compara una sola vez.
float filterWeight(float delta, float radius) {
    return 0.25 * max(1.0-abs(delta-radius),0.0)
         + 0.50 * max(1.0-abs(delta),0.0)
         + 0.25 * max(1.0-abs(delta+radius),0.0);
}

float filteredProjected(int index, vec2 uv, vec3 normal, vec3 towardLight, float bias) {
    vec2 grid = uv*uShadowResolution - 0.5;
    float radius = uFilterRadius*uShadowResolution/1024.0;
    ivec2 first = ivec2(floor(grid-vec2(radius)));
    ivec2 last = ivec2(floor(grid+vec2(radius)))+ivec2(1);
    float sum = 0.0;
    float orientation = sign(dot(normal, towardLight));
    float receiverLength = length(vPosition);
    for (int y = first.y; y <= last.y; ++y) {
        float rowWeight = filterWeight(float(y)-grid.y,radius);
        if (rowWeight == 0.0) continue;
        for (int x = first.x; x <= last.x; ++x) {
            float weight = filterWeight(float(x)-grid.x,radius) * rowWeight;
            vec2 center = (vec2(x,y)+0.5)/uShadowResolution;
            if (weight == 0.0 || outsideMap(center)) continue;
            if (index < 0) {
                sum += weight * directionalComparison(center,
                    texture(uDirectionalMap,center).r, normal, orientation, receiverLength, bias);
            } else {
                vec3 nearPoint = unprojectDepth(uSpotInverse[index],center,0.0);
                vec3 sampleLight = normalize(uSpots[index].position-nearPoint);
                if (dot(normal,towardLight)*dot(normal,sampleLight)>0.0)
                    sum += weight * projectedComparison(uSpotInverse[index],center,
                        spotDepth(index,center),normal,sampleLight,bias);
            }
        }
    }
    // Pasos fuera del mapa aportan luz; no renormalizar el borde.
    return sum;
}

float projectedShadow(
    sampler2D map,
    vec4 lightPosition,
    vec3 normal,
    vec3 towardLight,
    float minimumBias,
    float texelBias) {
    if (lightPosition.w <= 0)
        return 0;

    vec3 projectedPosition =
        lightPosition.xyz / lightPosition.w * 0.5 + 0.5;
    if (outsideShadowSupport(projectedPosition.xy)
        || projectedPosition.z < 0
        || projectedPosition.z > 1)
        return 0;

    vec2 mapSize = vec2(textureSize(map, 0));
    float bias = receiverBias(minimumBias, texelBias,
        uDirectionalWidth / mapSize.x, normal, towardLight);
    if (uFiltered)
        return filteredProjected(-1, projectedPosition.xy, normal, towardLight, bias);
    vec2 texelCenter = (floor(projectedPosition.xy*mapSize)+0.5)/mapSize;
    return projectedComparison(uDirectionalInverse,texelCenter,
        texture(map,texelCenter).r,normal,towardLight,bias);
}

float spotShadowForIndex(
    int index, vec4 lightPosition, vec3 normal, vec3 towardLight) {
    if (lightPosition.w <= 0)
        return 0;

    vec3 projectedPosition =
        lightPosition.xyz / lightPosition.w * 0.5 + 0.5;
    if (outsideShadowSupport(projectedPosition.xy)
        || projectedPosition.z < 0
        || projectedPosition.z > 1)
        return 0;

    vec2 mapSize = vec2(uShadowResolution);
    SpotLightData light = uSpots[index];
    float bias = receiverBias(light.minimumBias, light.texelBias,
        light.projectionWidth * lightPosition.w / mapSize.x, normal, towardLight);
    if (uFiltered)
        return filteredProjected(index, projectedPosition.xy, normal, towardLight, bias);
    vec2 texelCenter = (floor(projectedPosition.xy*mapSize)+0.5)/mapSize;
    vec3 sampleNear = unprojectDepth(uSpotInverse[index],texelCenter,0.0);
    vec3 sampleLight = normalize(light.position-sampleNear);
    if (dot(normal,towardLight)*dot(normal,sampleLight)<=0.0) return 0.0;
    return projectedComparison(uSpotInverse[index],texelCenter,
        spotDepth(index,texelCenter),normal,sampleLight,bias);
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
// Coordenadas de una cara explícita. Las caras vecinas se evalúan en una
// banda común para evitar que elegir el eje dominante cambie el filtro.
vec2 cubeFaceUV(vec3 d, int face) {
    if (face == 0) return vec2(-d.z,-d.y) / abs(d.x) * 0.5 + 0.5;
    if (face == 1) return vec2( d.z,-d.y) / abs(d.x) * 0.5 + 0.5;
    if (face == 2) return vec2( d.x, d.z) / abs(d.y) * 0.5 + 0.5;
    if (face == 3) return vec2( d.x,-d.z) / abs(d.y) * 0.5 + 0.5;
    if (face == 4) return vec2( d.x,-d.y) / abs(d.z) * 0.5 + 0.5;
    return vec2(-d.x,-d.y) / abs(d.z) * 0.5 + 0.5;
}

vec3 cubeFaceDirection(vec2 uv, int face) {
    vec2 c = uv * 2.0 - 1.0;
    if (face == 0) return vec3(1,-c.y,-c.x);
    if (face == 1) return vec3(-1,-c.y,c.x);
    if (face == 2) return vec3(c.x,1,c.y);
    if (face == 3) return vec3(c.x,-1,-c.y);
    if (face == 4) return vec3(c.x,-c.y,1);
    return vec3(-c.x,-c.y,-1);
}

float radialComparison(int index, vec3 ray, vec3 normal,
                       float planeDistance, float distanceToLight, float bias) {
    float normalProjection = dot(normal,ray);
    float depth = pointDepth(index,ray);
    if (depth >= 1.0 || planeDistance * normalProjection <= 0.0) return 0.0;
    float closest = depth * uPoints[index].range;
    float separation = (planeDistance - closest * normalProjection) * sign(planeDistance);
    float numericBias = 8.0 * 1.1920929e-7 * max(distanceToLight,closest);
    return separation > max(bias,numericBias) ? 1.0 : 0.0;
}

float filteredCubeFace(int index, int face, vec2 uv, vec3 normal,
                       float planeDistance, float distanceToLight, float bias) {
    vec2 grid = uv*uShadowResolution - 0.5;
    float radius = uFilterRadius*uShadowResolution/1024.0;
    ivec2 first = ivec2(floor(grid-vec2(radius)));
    ivec2 last = ivec2(floor(grid+vec2(radius)))+ivec2(1);
    float sum = 0.0;
    for (int y = first.y; y <= last.y; ++y) {
        float rowWeight = filterWeight(float(y)-grid.y,radius);
        if (rowWeight == 0.0) continue;
        for (int x = first.x; x <= last.x; ++x) {
            float weight = filterWeight(float(x)-grid.x,radius) * rowWeight;
            if (weight == 0.0) continue;
            vec2 center = (vec2(x,y)+0.5)/uShadowResolution;
            // El centro virtual fuera de cara se remapea a un texel vecino real.
            // No interpolar R32F ni comparar usando la dirección virtual.
            vec3 virtualRay = cubeFaceDirection(center,face);
            // Dentro de la cara ya es un centro real: no repetir selección y ajuste.
            vec3 ray = outsideMap(center)
                ? cubeTexelCenter(virtualRay,uShadowResolution)
                : normalize(virtualRay);
            sum += weight*radialComparison(index,ray,normal,planeDistance,distanceToLight,bias);
        }
    }
    return sum;
}

float filteredPoint(int index, vec3 direction, vec3 normal,
                    float planeDistance, float distanceToLight, float bias) {
    vec3 axes = abs(direction);
    float major = max(axes.x,max(axes.y,axes.z));
    // Banda que cubre el soporte del kernel y la reconstrucción bilineal.
    float band = min(1.0, 2.0 * (uFilterRadius / 1024.0 + 1.0 / uShadowResolution));
    vec3 weights = max(vec3(0),vec3(1) - (vec3(major)-axes) / (major*band));
    weights /= weights.x + weights.y + weights.z;
    float sum = 0.0;
    for (int axis = 0; axis < 3; ++axis) {
        if (weights[axis] == 0.0) continue;
        int face = 2*axis + (direction[axis] >= 0.0 ? 0 : 1);
        vec2 uv = cubeFaceUV(direction,face);
        sum += weights[axis]*filteredCubeFace(index,face,uv,
            normal,planeDistance,distanceToLight,bias);
    }
    return sum;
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
    float planeDistance = dot(normal, fromLight);
    float bias = receiverBias(light.minimumBias, light.texelBias,
        2.0 * distanceToLight / size, normal, towardLight);
    if (uFiltered)
        return filteredPoint(index,direction,normal,planeDistance,distanceToLight,bias);
    vec3 ray = cubeTexelCenter(direction,size);
    return radialComparison(index,ray,normal,planeDistance,distanceToLight,bias);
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
        ? uSpecular * pow(max(dot(normal, halfway), 0.0), materialShininess)
        : 0.0;

    return (1.0 - shadow) * toLinear(color) * strength
        * (albedo * diffuse + materialSpecular * specular);
}

// Parallax occlusion mapping. Blanco=alto, negro=profundo; repetición de UV.
// No modifica geometría, silueta ni mapas de sombras.
#ifndef TERRAIN_SURFACE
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

#endif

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
#ifdef TERRAIN_SURFACE
    vec2 rawDx = dFdx(vUV), rawDy = dFdy(vUV);
    TerrainSample surface = terrainSample(vUV, rawDx, rawDy, uTiling, transpose(tbn) * towardView);
    float terrainAlpha = uOpacity * terrainOpacity(vUV, rawDx, rawDy, uTiling);
    if (uAlphaMask && terrainAlpha < uAlphaCutoff) discard;
    vec3 albedo = toLinear(uColor) * surface.albedo;
    normal = normalize(tbn * surface.normalTS);
    materialSpecular = surface.specular;
    materialShininess = surface.shininess;
    float ao = surface.ao;
#else
    materialShininess = uShininess;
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
#endif
    vec3 result = albedo * uAmbient * ao;

    if (uDirectionalEnabled) {
        vec3 towardLight = normalize(-uDirectionalDirection);
        float shadow = uDirectionalShadows
            ? projectedShadow(
                uDirectionalMap,
                vDirectionalPosition,
                geometricNormal,
                towardLight,
                uDirectionalMinimumBias,
                uDirectionalTexelBias)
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
#ifdef TERRAIN_SURFACE
        outputAlpha = clamp(terrainAlpha, 0.0, 1.0);
#else
        outputAlpha = surfaceOpacity(uv, detailDx, detailDy);
#endif
    }
    // Mezcla solo RGB en espacio lineal; conserva cobertura y profundidad.
    if (uFogEnabled && uFogDensity > 0.0) {
        float distanceToCamera = length(vPosition - uViewPosition);
        float visibility = clamp(exp(-pow(distanceToCamera * uFogDensity,
                                          uFogGradient)), 0.0, 1.0);
        result = mix(toLinear(uFogColor), result, visibility);
    }
    fragmentColor = vec4(result, outputAlpha);
}
