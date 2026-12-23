#include <GL/glew.h>
#include <cmath>

void UpdateTask3(GLfloat elapsedTime, GLfloat (*modelMatrices)[16], GLsizei modelCount)
{
    struct ModelParameters
    {
        GLfloat scale;
        GLfloat orbitRadius;
        GLfloat orbitSpeed;
        GLfloat initialAngle;
        GLfloat rotationSpeed;
    };

    constexpr ModelParameters models[] = {
        { 0.65f, 0.0f, 0.0f, 0.0f, 0.5f },
        { 0.18f, 1.1f, 0.8f, 0.0f, 1.4f },
        { 0.22f, 1.65f, 0.6f, 1.3f, 1.1f },
        { 0.26f, 2.3f, 0.45f, 2.6f, 0.9f },
        { 0.20f, 2.9f, 0.35f, 3.9f, 1.3f },
        { 0.24f, 3.5f, 0.25f, 5.2f, 0.7f }
    };
    constexpr GLsizei parameterCount = sizeof(models) / sizeof(models[0]);

    for (GLsizei i = 0; i < modelCount; ++i)
    {
        const ModelParameters& model = models[i < parameterCount ? i : parameterCount - 1]; //эт шоб если добавить еще объект ему применились свойства последнего
        GLfloat orbitAngle = model.initialAngle + model.orbitSpeed * elapsedTime;
        GLfloat rotationAngle = model.rotationSpeed * elapsedTime;
        GLfloat c = std::cos(rotationAngle) * model.scale;
        GLfloat s = std::sin(rotationAngle) * model.scale;

        GLfloat matrix[16] = { //в формате column-major масштабирование × вращение вокруг Y × одинаковое масштабирование по всем осям
            c, 0.0f, -s, 0.0f,
            0.0f, model.scale, 0.0f, 0.0f,
            s, 0.0f, c, 0.0f,
            model.orbitRadius * std::cos(orbitAngle), 0.0f,
            model.orbitRadius * std::sin(orbitAngle), 1.0f
        };

        for (int j = 0; j < 16; ++j)
            modelMatrices[i][j] = matrix[j];
    }
}
