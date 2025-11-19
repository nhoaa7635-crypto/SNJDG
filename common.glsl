#version 300 es
precision highp float;

/////////////// 常量
const float PI = 3.14159265359;

/////////////// Fresnel-Schlick
vec3 fresnelSchlick(float cosTheta, vec3 F0){
    return F0 + (1.0 - F0)*pow(1.0 - cosTheta, 5.0);
}

/////////////// GGX / Trowbridge-Reitz NDF
float DistributionGGX(vec3 N, vec3 H, float roughness){
    float a = roughness*roughness;
    float a2 = a*a;
    float NdotH = max(dot(N,H), 0.0);
    float NdotH2 = NdotH*NdotH;

    float denom = (NdotH2 * (a2 - 1.0) + 1.0);
    denom = PI * denom * denom;
    return a2 / max(denom, 1e-5);
}

/////////////// Geometry Schlick-GGX
float GeometrySchlickGGX(float NdotV, float k){
    return NdotV / (NdotV * (1.0 - k) + k);
}
float GeometrySmith(vec3 N, vec3 V, vec3 L, float k){
    float NdotV = max(dot(N,V), 0.0);
    float NdotL = max(dot(N,L), 0.0);
    float ggx1 = GeometrySchlickGGX(NdotV, k);
    float ggx2 = GeometrySchlickGGX(NdotL, k);
    return ggx1 * ggx2;
}

/////////////// Utility: Tangent-space normal from normal map (expects normal map in [0,1])
vec3 applyNormalMap(vec3 N, vec3 T, vec3 B, vec3 normalMapSample){
    vec3 n = normalMapSample * 2.0 - 1.0;
    // TBN * n
    return normalize(n.x * T + n.y * B + n.z * N);
}

/////////////// Simple 2D noise (if you don't have textures; small hash)
float hash(vec2 p){
    return fract(sin(dot(p, vec2(127.1,311.7))) * 43758.5453123);
}
float noise2(vec2 p){
    vec2 i = floor(p);
    vec2 f = fract(p);
    // four corners
    float a = hash(i);
    float b = hash(i + vec2(1.0, 0.0));
    float c = hash(i + vec2(0.0, 1.0));
    float d = hash(i + vec2(1.0, 1.0));
    vec2 u = f*f*(3.0-2.0*f);
    return mix(a, b, u.x) + (c - a)*u.y*(1.0 - u.x) + (d - b)*u.x*u.y;
}
