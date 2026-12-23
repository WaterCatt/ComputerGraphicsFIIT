#version 330 core

in vec3 coord;
in vec3 normal;
in vec2 texCoord;

uniform vec3 position;
uniform float angle;
uniform float scale;
uniform mat4 view;
uniform mat4 projection;

out vec3 point;
out vec3 n;
out vec2 uv;

void main()
{
    float c = cos(angle);
    float s = sin(angle);

    mat3 rotation = mat3(c, 0, s, 0, 1, 0, -s, 0, c);

    point = position + rotation * coord * scale;
    n = rotation * normal;
    uv = texCoord;

    gl_Position = projection * view * vec4(point, 1);
}
