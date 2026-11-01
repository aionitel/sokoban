#version 330

in vec2 texCoord;
in vec3 groundPos;

uniform sampler2D texture0;
uniform vec4 colDiffuse;
uniform vec3 light_dir;

uniform sampler2D shadowMap;
uniform mat4 lightVP;
uniform float shadowTexel;
uniform float shadowBias;

out vec4 finalColor;

float shadow_factor(vec3 N)
{
    vec4 p = lightVP * vec4(groundPos, 1.0);
    vec3 c = p.xyz / p.w * 0.5 + 0.5;

    if (c.z > 1.0 || c.x < 0.0 || c.x > 1.0 || c.y < 0.0 || c.y > 1.0)
        return 0.0;

    float ndl = max(dot(N, light_dir), 0.0);
    float bias = shadowBias * (1.0 + 2.0 * (1.0 - ndl));

    float shadow = 0.0;
    for (int x = -1; x <= 1; x++) {
        for (int y = -1; y <= 1; y++) {
            float d = texture(shadowMap, c.xy + vec2(x, y) * shadowTexel).r;
            shadow += (c.z - bias > d) ? 1.0 : 0.0;
        }
    }
    return shadow / 9.0;
}

void main()
{
    vec4 tex = texture(texture0, texCoord);
    if (tex.a < 0.5) discard;

    vec3 lightColor = vec3(1.0, 0.95, 0.9);
    float ambient = 0.4;
    float diffuseStrength = 0.7;

    vec3 N = vec3(0.0, 1.0, 0.0);   // matches your all-up grass normals
    float diffuse = max(dot(N, light_dir), 0.0) * diffuseStrength;
    diffuse *= (1.0 - shadow_factor(N));

    vec3 lighting = (ambient + diffuse) * lightColor;
    finalColor = vec4(tex.rgb * colDiffuse.rgb * lighting, 1.0);
}
