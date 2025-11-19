#version 330 core

in vec3 v_worldPos;
in vec2 v_uv;
in vec3 v_normal;

out vec4 FragColor;

uniform sampler2D u_cloudMap; // alpha or brightness defines cloud density
uniform vec3 u_sunDirection;
uniform float u_cloudOpacity; // 0..1
uniform float u_cloudSpeed; // for scrolling (time-based handled in uniform)
uniform float u_cloudCoverage; // 0..1 global multiplier
uniform vec3 u_cameraPos;
uniform float u_cloudAltitude; // not used here except for LOD

const float PI = 3.14159265359;

/////////////// Utility: Tangent-space normal from normal map (expects normal map in [0,1])
vec3 applyNormalMap(vec3 N, vec3 T, vec3 B, vec3 normalMapSample){
    vec3 n = normalMapSample * 2.0 - 1.0;
    // TBN * n
    return normalize(n.x * T + n.y * B + n.z * N);
}

void main(){
    float d = texture(u_cloudMap, v_uv).r;
    d = smoothstep(0.5 - 0.2*(1.0-u_cloudCoverage), 0.9, d); // tweak threshold
    float NdotL = max(dot(normalize(v_normal), -u_sunDirection), 0.0);
    // light scatter on clouds: brighter on sunlit side
    float light = 0.6 + 0.4 * pow(NdotL, 1.5);
    vec3 cloudColor = vec3(1.0) * light;

    float alpha = d * u_cloudOpacity;
    // darken in shadow (approx)
    alpha *= mix(0.6, 1.0, NdotL);

    FragColor = vec4(cloudColor, alpha);
}
