#version 330 core

in vec3 v_worldPos;
in vec3 v_normal;
in vec2 v_uv;
in vec3 v_viewPos;

out vec4 FragColor;

uniform vec3 u_cameraPos;
uniform vec3 u_sunDirection;
uniform vec3 u_sunColor;
uniform float u_sunIntensity;

uniform sampler2D u_oceanNormalMap;
uniform float u_oceanRoughness;
uniform vec3 u_oceanColor;
uniform float u_fresnelPower; // how strong

const float PI = 3.14159265359;

/////////////// Utility: Tangent-space normal from normal map (expects normal map in [0,1])
vec3 applyNormalMap(vec3 N, vec3 T, vec3 B, vec3 normalMapSample){
    vec3 n = normalMapSample * 2.0 - 1.0;
    // TBN * n
    return normalize(n.x * T + n.y * B + n.z * N);
}

void main(){
    vec3 N = normalize(v_normal);
    vec3 V = normalize(u_cameraPos - v_worldPos);
    vec3 L = normalize(u_sunDirection);
    vec3 H = normalize(L + V);

    // normal perturbation
    vec3 nmap = texture(u_oceanNormalMap, v_uv).rgb;
    vec3 T = normalize(vec3(1.0, 0.0, 0.0));
    vec3 B = normalize(cross(N, T));
    N = applyNormalMap(N, T, B, nmap);

    float NdotL = max(dot(N, L), 0.0);
    float NdotV = max(dot(N, V), 0.0);

    // Fresnel + specular
    float F = pow(1.0 - NdotV, u_fresnelPower);
    float spec = pow(max(dot(H, N), 0.0), 1.0 / max(0.001, u_oceanRoughness));

    vec3 specColor = u_sunColor * u_sunIntensity * spec * F;

    // simple diffuse reflection approximated by environment color (here oceanColor)
    vec3 col = u_oceanColor * 0.3 + specColor;

    // tone/gamma
    col = pow(col, vec3(1.0/2.2));

    FragColor = vec4(col, 1.0);
}
