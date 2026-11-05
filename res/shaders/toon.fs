#version 330

in vec3 normal;
in vec3 worldPos;
in vec2 texCoord;
in vec4 color;

uniform sampler2D texture0;
uniform vec4 colDiffuse;
uniform vec3 light_dir;

uniform sampler2D shadowMap;
uniform mat4 lightVP;
uniform float shadowTexel;
uniform float shadowBias;

out vec4 finalColor;

// More bands = smoother-looking gradation, still clearly toon-like
const float TOON_LEVELS = 4.0;

// Wider edge blend between bands (1.0 = default, higher = softer)
const float TOON_EDGE_SOFTNESS = 4.0;

float shadow_factor(vec3 N) {
    vec4 p = lightVP * vec4(worldPos, 1.0);
    vec3 c = p.xyz / p.w * 0.5 + 0.5;

    // Outside the shadow map: treat as lit.
    if (c.z > 1.0 || c.x < 0.0 || c.x > 1.0 || c.y < 0.0 || c.y > 1.0)
        return 0.0;

    float ndl = max(dot(N, light_dir), 0.0);
    float bias = shadowBias * (1.0 + 2.0 * (1.0 - ndl));   // more bias at grazing angles

    // 3x3 PCF for soft edges.
    float shadow = 0.0;
    for (int x = -1; x <= 1; x++) {
        for (int y = -1; y <= 1; y++) {
            float d = texture(shadowMap, c.xy + vec2(x, y) * shadowTexel).r;
            shadow += (c.z - bias > d) ? 1.0 : 0.0;
        }
    }
    return shadow / 9.0;
}

// Quantizes a 0..1 lighting value into flat bands with a soft, anti-aliased edge.
float toonBands(float value) {
    float x = value * TOON_LEVELS;
    float band = floor(x);
    float f = x - band;

    // Screen-space width of one pixel in band units, widened for softer transitions.
    float w = max(fwidth(x), 1e-4) * TOON_EDGE_SOFTNESS;
    float edge = smoothstep(1.0 - w, 1.0, f);

    return clamp((band + edge) / TOON_LEVELS, 0.0, 1.0);
}

void main() {
    // 1. Directional light (sun vector)
    vec3 lightDir = normalize(vec3(0.5, 1.0, 0.3));

    // 2. Softer look
    vec3 lightColor = vec3(1.0, 0.95, 0.9); // Slight warm tint for sun
    float ambient = 0.5;                    // Raised so shadowed areas are not so dark
    float diffuseStrength = 0.5;            // Lowered so lit areas don't blow out (ambient + diffuse <= 1.0)

    vec3 N = normalize(normal);

    // 3. Toon diffuse: Lambert term quantized into bands instead of a smooth gradient
    float ndl = max(dot(N, light_dir), 0.0);
    float diffuse = toonBands(ndl) * diffuseStrength;

    // Shadows only remove direct light; ambient stays.
    diffuse *= (1.0 - shadow_factor(N));

    // 4. Combine
    vec3 lighting = (ambient + diffuse) * lightColor;

    vec4 tex = texture(texture0, texCoord);

    finalColor = vec4(tex.rgb * colDiffuse.rgb * lighting,
                      tex.a * colDiffuse.a);
}
