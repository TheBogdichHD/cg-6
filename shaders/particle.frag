#version 330 core
in vec2 vTexCoord;
in vec4 vColor;

out vec4 FragColor;

uniform int uRenderMode;
uniform sampler2D uParticleTex;
uniform float uTime;

float softDisk(vec2 p, vec2 center, float radius) {
    float d = length(p - center);
    return 1.0 - smoothstep(radius * 0.52, radius, d);
}

float hash21(vec2 p) {
    p = fract(p * vec2(123.34, 456.21));
    p += dot(p, p + 45.32);
    return fract(p.x * p.y);
}

float valueNoise(vec2 p) {
    vec2 i = floor(p);
    vec2 f = fract(p);

    float a = hash21(i);
    float b = hash21(i + vec2(1.0, 0.0));
    float c = hash21(i + vec2(0.0, 1.0));
    float d = hash21(i + vec2(1.0, 1.0));

    vec2 u = f * f * (3.0 - 2.0 * f);
    return mix(mix(a, b, u.x), mix(c, d, u.x), u.y);
}

float fbm(vec2 p) {
    float value = 0.0;
    float amp = 0.5;
    float freq = 1.0;
    for(int i = 0; i < 4; ++i) {
        value += amp * valueNoise(p * freq);
        freq *= 2.03;
        amp *= 0.5;
    }
    return value;
}

float cloudDensity(vec2 p, float time) {
    vec2 drift = vec2(time * 0.007, time * 0.003);
    vec2 q = p * vec2(1.1, 1.45);

    float low = fbm(q * 1.4 + drift);
    float mid = fbm(q * 2.7 - drift * 1.5);
    float high = fbm(q * 5.2 + vec2(1.7, -2.4) + drift * 2.2);

    float warped = low * 0.65 + mid * 0.45;
    float structure = warped + high * 0.18;

    float edge = 1.0 - smoothstep(0.55, 1.25, length(q));
    float density = (structure - 0.46) * 1.9;
    return clamp(density * edge, 0.0, 1.0);
}

float cloudMask(vec2 p) {
    float m = 0.0;
    m += softDisk(p, vec2(-0.35, -0.05), 0.74) * 0.82;
    m += softDisk(p, vec2(0.00, 0.12), 0.82) * 0.90;
    m += softDisk(p, vec2(0.38, -0.02), 0.70) * 0.78;
    m += softDisk(p, vec2(-0.10, -0.28), 0.66) * 0.68;

    float edgeFade = 1.0 - smoothstep(0.85, 1.25, length(p));
    return clamp(m * edgeFade, 0.0, 1.0);
}

float cloudLighting(vec2 p, float density, float time) {
    const float eps = 0.035;
    float dx = cloudDensity(p + vec2(eps, 0.0), time) - density;
    float dy = cloudDensity(p + vec2(0.0, eps), time) - density;
    vec3 normal = normalize(vec3(-dx * 1.8, -dy * 1.8, 1.0));

    vec3 lightDir = normalize(vec3(-0.22, 0.88, 0.42));
    float diffuse = clamp(dot(normal, lightDir), 0.0, 1.0);

    float innerOcclusion = smoothstep(0.20, 0.92, density);
    float skylight = mix(0.76, 1.03, diffuse);
    return skylight * mix(1.0, 0.82, innerOcclusion);
}

void main() {
    float alphaMask = 1.0;
    float colorMultiplier = 1.0;
    if(uRenderMode == 1) {
        alphaMask = texture(uParticleTex, vTexCoord).a;
    } else if(uRenderMode == 2) {
        vec2 p = vTexCoord * 2.0 - 1.0;
        float density = cloudDensity(p, uTime);
        float bottomBoost = smoothstep(0.95, -0.85, p.y);
        alphaMask = density * mix(0.72, 1.14, bottomBoost);
        colorMultiplier = cloudLighting(p, density, uTime);
    } else {
        vec2 p = vTexCoord * 2.0 - 1.0;
        float radius = dot(p, p);
        if(radius > 1.0) {
            discard;
        }

        alphaMask = smoothstep(1.0, 0.0, radius);
    }

    float alpha = vColor.a * alphaMask;
    if(alpha <= 0.001) {
        discard;
    }
    FragColor = vec4(vColor.rgb * colorMultiplier, alpha);
}
