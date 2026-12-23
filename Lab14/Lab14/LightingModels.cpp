#include <GL/glew.h>

// Участник 3
const char* LightingModelShaderSource()
{
    // TODO: model 0 — Фонг; 1 — Toon; 2 — третья модель освещения.
    return R"(
vec3 shadeSurface(vec3 albedo, vec3 position, vec3 normal, vec3 viewPosition, int model)
{
    return albedo;
}
)";
}

void SetLightingModelUniforms(GLuint program, int model)
{
    glUniform1i(glGetUniformLocation(program, "lightingModel"), model);
    // TODO: передать здесь дополнительные параметры материала.
}
