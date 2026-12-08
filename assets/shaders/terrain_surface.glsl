// Insertado por ShaderProgram solo en fragment shaders de variante Terrain.
// No contiene iluminación: lit.frag conserva una única implementación compartida.
uniform sampler2DArray uTerrainAlbedo;
uniform sampler2DArray uTerrainNormal;
uniform sampler2DArray uTerrainHeight;
uniform sampler2DArray uTerrainAO;
uniform sampler2DArray uTerrainSpecular;
uniform sampler2DArray uTerrainOpacity;
uniform sampler2D uTerrainBlend;

struct TerrainLayer {
    vec3 color; // Uniforms ya convertidos a lineal por TerrainSurface.
    vec3 specularColor; // Incluye la intensidad especular de la capa.
    vec2 tiling;
    float shininess;
    float normalStrength;
    float heightScale;
    float occlusionStrength;
    float opacity;
    bool hasNormal;
    bool hasHeight;
    bool flipNormalY;
};
uniform TerrainLayer uTerrainLayers[4];

vec4 terrainWeights(vec2 uv, vec2 dx, vec2 dy) {
    vec3 rgb = clamp(textureGrad(uTerrainBlend, uv, dx, dy).rgb, 0.0, 1.0);
    vec4 weights = vec4(max(1.0 - rgb.r - rgb.g - rgb.b, 0.0), rgb);
    return weights / max(dot(weights, vec4(1)), 0.000001);
}

float terrainOpacity(vec2 uv, vec2 dx, vec2 dy, vec2 tiling) {
    vec4 weights = terrainWeights(uv, dx, dy);
    float opacity = 0.0;
    for (int i = 0; i < 4; ++i) {
        vec2 scale = tiling * uTerrainLayers[i].tiling;
        vec3 coords = vec3(uv * scale, float(i));
        opacity += weights[i] * uTerrainLayers[i].opacity
            * textureGrad(uTerrainAlbedo, coords, dx * scale, dy * scale).a
            * textureGrad(uTerrainOpacity, coords, dx * scale, dy * scale).r;
    }
    return clamp(opacity, 0.0, 1.0);
}

// POM por capa, exclusivamente visual; no modifica vértices, colisiones ni sombras.
vec2 terrainParallax(int layer, vec2 uv, vec3 viewTS, vec2 dx, vec2 dy) {
    float scale = uTerrainLayers[layer].heightScale;
    if (!uTerrainLayers[layer].hasHeight || scale <= 0.0 || viewTS.z <= 0.05) return uv;
    float count = mix(64.0, 24.0, clamp(abs(viewTS.z), 0.0, 1.0));
    float stepDepth = 1.0 / count;
    vec2 stepUV = viewTS.xy / max(viewTS.z, 0.1) * scale / count;
    vec2 current = uv;
    float depth = 0.0;
    float mapDepth = 1.0 - textureGrad(uTerrainHeight, vec3(current, layer), dx, dy).r;
    for (int j = 0; j < 64; ++j) {
        if (depth >= mapDepth) break;
        current -= stepUV;
        depth += stepDepth;
        mapDepth = 1.0 - textureGrad(uTerrainHeight, vec3(current, layer), dx, dy).r;
    }
    vec2 previous = current + stepUV;
    float after = mapDepth - depth;
    float before = 1.0 - textureGrad(uTerrainHeight, vec3(previous, layer), dx, dy).r - depth + stepDepth;
    float delta = after - before;
    float weight = abs(delta) > 0.000001 ? clamp(after / delta, 0.0, 1.0) : 0.0;
    return mix(current, previous, weight);
}

struct TerrainSample {
    vec3 albedo;
    vec3 normalTS;
    vec3 specular;
    float shininess;
    float ao;
};

TerrainSample terrainSample(vec2 rawUV, vec2 dx, vec2 dy, vec2 tiling, vec3 viewTS) {
    vec4 weights = terrainWeights(rawUV, dx, dy);
    TerrainSample result;
    result.albedo = vec3(0);
    result.normalTS = vec3(0);
    result.specular = vec3(0);
    result.shininess = 0.0;
    result.ao = 0.0;
    // Sin descarte/ramas por peso: las derivadas desplazadas se evalúan para
    // todas las capas antes del alpha test. Array layer no es un índice de sampler.
    for (int i = 0; i < 4; ++i) {
        TerrainLayer layer = uTerrainLayers[i];
        vec2 scale = tiling * layer.tiling;
        vec2 uv = terrainParallax(i, rawUV * scale, viewTS, dx * scale, dy * scale);
        vec2 detailDx = dFdx(uv), detailDy = dFdy(uv);
        vec3 coords = vec3(uv, float(i));
        float w = weights[i];
        result.albedo += w * layer.color * textureGrad(uTerrainAlbedo, coords, detailDx, detailDy).rgb;
        vec3 n = vec3(0,0,1);
        if (layer.hasNormal) {
            n = textureGrad(uTerrainNormal, coords, detailDx, detailDy).xyz * 2.0 - 1.0;
            n.xy *= layer.normalStrength;
            if (layer.flipNormalY) n.y = -n.y;
            n = dot(n,n) > 0.000001 ? normalize(n) : vec3(0,0,1);
        }
        result.normalTS += w * n;
        result.specular += w * layer.specularColor * textureGrad(uTerrainSpecular, coords, detailDx, detailDy).rgb;
        result.shininess += w * layer.shininess;
        result.ao += w * mix(1.0, textureGrad(uTerrainAO, coords, detailDx, detailDy).r,
                            clamp(layer.occlusionStrength, 0.0, 1.0));
    }
    result.normalTS = dot(result.normalTS, result.normalTS) > 0.000001
        ? normalize(result.normalTS) : vec3(0,0,1);
    result.shininess = max(result.shininess, 1.0);
    return result;
}
