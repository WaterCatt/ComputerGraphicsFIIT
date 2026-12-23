#include <GL/glew.h>

// Участник 2
const char* LightShaderSource()
{
    // TODO: pointLight — точечный источник с затуханием по расстоянию.
    // TODO: directionalLight — направленный источник без положения и затухания.
    // TODO: spotLight — прожектор с положением, направлением, конусом и затуханием.
    return R"(
struct LightSample {
    vec3 direction;
    vec3 radiance;
};

LightSample pointLight(vec3 worldPosition) {
    return LightSample(vec3(0.0, 1.0, 0.0), vec3(0.0));
}

LightSample directionalLight(vec3 worldPosition) {
    return LightSample(vec3(0.0, 1.0, 0.0), vec3(0.0));
}

LightSample spotLight(vec3 worldPosition) {
    return LightSample(vec3(0.0, 1.0, 0.0), vec3(0.0));
}
)";
}

void SetLightUniforms(GLuint program)
{
    // TODO: передать положение, направление, интенсивность и угол конуса, где требуется.
    (void)program;
}
