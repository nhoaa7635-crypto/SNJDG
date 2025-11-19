#version 330 core

in vec3 v_worldPos;
in vec3 v_normal;
in vec2 v_uv;
in vec3 v_tangent;
in vec3 v_bitangent;
in vec3 v_viewPos;

out vec4 FragColor;

// --- Uniforms ---
uniform vec3 u_cameraPos;
uniform vec3 u_sunDirection; // normalized (world space), points TO sun (i.e. light dir)
uniform vec3 u_sunColor;
uniform float u_sunIntensity;

uniform sampler2D u_albedo; // RGB color map
uniform sampler2D u_normalMap; // normal map in tangent space
uniform sampler2D u_roughnessMap; // roughness in R
uniform sampler2D u_metallicMap; // metallic in R
uniform sampler2D u_emissiveMap; // night lights (RGB)
uniform sampler2D u_occlusionMap; // ambient occlusion

uniform bool u_useNormalMap;
uniform bool u_useEmissive;
uniform float u_atmosphereFactor; // from atmosphere shader or simple falloff [0..1]
uniform vec3 u_ambientColor;
uniform float u_exposure;

// 包含公共函数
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

void main(){
    // surface properties
    vec3 albedo = pow(texture(u_albedo, v_uv).rgb, vec3(2.2)); // assume sRGB -> linear
    float roughness = clamp(texture(u_roughnessMap, v_uv).r, 0.04, 1.0);
    float metallic = clamp(texture(u_metallicMap, v_uv).r, 0.0, 1.0);
    float ao = texture(u_occlusionMap, v_uv).r;

    // normal
    vec3 N = normalize(v_normal);
    if(u_useNormalMap){
        vec3 nmap = texture(u_normalMap, v_uv).rgb;
        N = applyNormalMap(N, v_tangent, v_bitangent, nmap);
    }

    // vectors
    vec3 V = normalize(u_cameraPos - v_worldPos);
    vec3 L = normalize(u_sunDirection);
    vec3 H = normalize(V + L);

    // Cook-Torrance BRDF
    float NdotL = max(dot(N, L), 0.0);
    float NdotV = max(dot(N, V), 0.0);
    float NdotH = max(dot(N, H), 0.0);
    float VdotH = max(dot(V, H), 0.0);

    // Fresnel
    vec3 F0 = mix(vec3(0.04), albedo, metallic);
    vec3 F = fresnelSchlick(max(dot(H, V), 0.0), F0);

    // Distribution
    float D = DistributionGGX(N, H, roughness);
    // Geometry
    float k = (roughness + 1.0);
    k = (k*k) / 8.0; // UE4 style remapping
    float G = GeometrySmith(N, V, L, k);

    vec3 numerator = D * G * F;
    float denom = 4.0 * max(NdotV * NdotL, 1e-5);
    vec3 specular = numerator / denom;

    // diffuse (energy-conserving)
    vec3 kS = F; // specular portion
    vec3 kD = vec3(1.0) - kS;
    kD *= 1.0 - metallic;

    vec3 diffuse = kD * albedo / PI;

    // Direct lighting
    vec3 Lo = (diffuse + specular) * u_sunColor * u_sunIntensity * NdotL;

    // Ambient / IBL (very simplified)
    vec3 ambient = u_ambientColor * albedo * ao * (1.0 - metallic);

    // Night lights: multiply emissive by (1 - NdotL) near nightside and atmospheric fade
    vec3 emissive = vec3(0.0);
    if(u_useEmissive){
        float nightFactor = clamp(1.0 - NdotL, 0.0, 1.0);
        vec3 nightTex = pow(texture(u_emissiveMap, v_uv).rgb, vec3(2.2));
        emissive = nightTex * nightFactor;
    }

    // Final color
    vec3 color = ambient + Lo + emissive;

    // Apply simple atmospheric scattering tint (u_atmosphereFactor passed from atmosphere shader)
    // atmosphere factor near limb will be higher; here we soften with NdotV
    color = mix(color, color + vec3(0.05, 0.12, 0.2) * u_atmosphereFactor, u_atmosphereFactor*0.8);

    // Tone mapping + gamma
    vec3 mapped = vec3(1.0) - exp(-color * u_exposure);
    mapped = pow(mapped, vec3(1.0/2.2));

    FragColor = vec4(mapped, 1.0);
}
