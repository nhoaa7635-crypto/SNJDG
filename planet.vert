#version 330 core

layout(location = 0) in vec3 a_position; // model-space
layout(location = 1) in vec3 a_normal;
layout(location = 2) in vec2 a_uv;
layout(location = 3) in vec3 a_tangent; // optional

uniform mat4 u_model;
uniform mat4 u_view;
uniform mat4 u_proj;
uniform mat3 u_normalMatrix; // inverse transpose model matrix
uniform float u_heightScale; // 地形高度缩放
uniform sampler2D u_heightMap; // 高度贴图（optional）
uniform bool u_useHeightMap;

out vec3 v_worldPos;
out vec3 v_normal;
out vec2 v_uv;
out vec3 v_tangent;
out vec3 v_bitangent;
out vec3 v_viewPos;

void main(){
    vec3 pos = a_position;

    if(u_useHeightMap){
        // assume a_uv maps to heightmap on sphere
        float h = texture(u_heightMap, a_uv).r;
        pos += a_normal * (h * u_heightScale);
    }

    vec4 worldPos = u_model * vec4(pos, 1.0);
    v_worldPos = worldPos.xyz;
    v_normal = normalize(u_normalMatrix * a_normal);

    // build tangent-bitangent in world space (if tangent provided)
    vec3 T = normalize(u_normalMatrix * a_tangent);
    vec3 B = normalize(cross(v_normal, T));
    v_tangent = T;
    v_bitangent = B;

    v_uv = a_uv;

    // view position in world space (camera pos should be set in uniform)
    // but pass view-space pos for some effects
    vec4 viewPos4 = u_view * worldPos;
    v_viewPos = -viewPos4.xyz;

    gl_Position = u_proj * viewPos4;
}
