#version 330 core

in vec3 v_worldPos;
in vec3 v_normal;
in vec2 v_uv;
out vec4 FragColor;

uniform vec3 u_cameraPos;
uniform vec3 u_sunDirection; // points TO sun
uniform vec3 u_sunColor;
uniform float u_sunIntensity;

uniform float u_planetRadius;
uniform float u_atmosphereRadius; // planetRadius * 1.02..1.07
uniform vec3 u_rayleighScattering; // e.g. vec3(5.5e-6,13.0e-6,22.4e-6) scaled
uniform vec3 u_mieScattering;      // e.g. vec3(21e-6)
uniform float u_mieG; // 0.76

const float PI = 3.14159265359;

// Simplified atmospheric scattering approximation based on view angle and limb
void main(){
    vec3 viewDir = normalize(v_worldPos - u_cameraPos);
    float cosViewSun = dot(viewDir, u_sunDirection);

    // View angle to horizon
    float NdotV = max(dot(normalize(v_normal), -viewDir), 0.0);
    // limb falloff
    float limb = smoothstep(0.0, 0.35, 1.0 - NdotV);

    // Rayleigh approx: stronger at limb and towards sun side
    float rayleighPhase = (3.0/(16.0*PI)) * (1.0 + cosViewSun*cosViewSun);
    float miePhase = (1.0/(4.0*PI)) * ((1.0 - u_mieG*u_mieG) / pow(1.0 + u_mieG*u_mieG - 2.0*u_mieG*cosViewSun, 1.5));

    vec3 ray = u_rayleighScattering * rayleighPhase;
    vec3 mie = u_mieScattering * miePhase;

    // distance factor (thicker near limb)
    float distFactor = pow(limb, 0.6);

    vec3 col = (ray + mie) * u_sunColor * u_sunIntensity * distFactor;

    // Add slight horizon glow
    float horizon = smoothstep(0.0, 0.8, limb);
    col += vec3(0.2, 0.35, 0.6) * horizon * 0.35;

    // clamp + gamma
    vec3 outc = 1.0 - exp(-col);
    outc = pow(outc, vec3(1.0/2.2));

    // use additive blending when drawing this shader
    FragColor = vec4(outc, mix(0.25, 0.8, limb));
}
