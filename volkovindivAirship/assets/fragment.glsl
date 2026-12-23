#version 330 core

in vec3 point;
in vec3 n;
in vec2 uv;

uniform sampler2D textureAtlas;
uniform sampler2D normalMap;
uniform sampler2D snow;
uniform vec3 lights[4];
uniform vec2 sight;
uniform float angle;
uniform bool field;

out vec4 color;

void main()
{
    vec3 normal = normalize(n);
    vec4 tex = texture(textureAtlas, uv);

    if (field) tex = texture(snow, uv);
    else if (uv.y < 0.375)
    {
        vec3 axis = vec3(-sin(angle), 0, cos(angle));
        vec3 bitangent = normalize(cross(normal, axis));
        vec3 tangent = cross(bitangent, normal);

        vec2 coords = vec2(uv.x, uv.y / 0.375);
        vec3 relief = texture(normalMap, coords).rgb * 2 - 1;

        mat3 basis = mat3(tangent, bitangent, normal);
        normal = normalize(basis * relief);
    }

    vec3 sun = normalize(vec3(0.6, 1, 0.35));
    float diffuse = max(dot(normal, sun), 0);
    vec3 light = vec3(0.35, 0.38, 0.45) + 0.5 * diffuse;

    for (int i = 0; i < lights.length(); i++)
    {
        vec3 v = lights[i] - point;
        float k = max(dot(normal, normalize(v)), 0);

        light += vec3(1, 0.47, 0.1) * k * 12 / (1 + dot(v, v));
    }

    vec3 result = mix(tex.rgb, tex.rgb * light, tex.a);

    if (sight.x > 0)
    {
        vec2 d = abs(gl_FragCoord.xy - sight);

        if (min(d.x, d.y) < 1.5 && max(d.x, d.y) < 13) result = vec3(0.85, 0.04, 0.1);
    }

    color = vec4(result, 1);
}
