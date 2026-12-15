#include <GL/glew.h>
#include <stdexcept>

extern const char* VertexShaderSource;
extern GLuint InitShader(const char* vertexSource, const char* fragmentSource);
extern void CheckOpenGLError(const char* operation);

static GLuint program2;
static GLint coord2, color2;

void InitTask2()
{
    const char* fragmentShader = R"(
        #version 330 core
        uniform vec4 figureColor;
        out vec4 color;

        void main() {
            color = figureColor;
        }
    )";

    program2 = InitShader(VertexShaderSource, fragmentShader);
    coord2 = glGetAttribLocation(program2, "coord");
    color2 = glGetUniformLocation(program2, "figureColor");

    if (coord2 == -1) throw std::runtime_error("coord not found");

    if (color2 == -1) throw std::runtime_error("figureColor not found");

    CheckOpenGLError("InitTask2");
}

void DrawTask2(GLuint vao, GLuint vbo, const GLint* first, const GLsizei* count) // first указатель на массив начальных индексов каждой фигуры, count на массив количеств вершин каждой фигуры
{
    const GLfloat colors[3][4] = 
    {
        { 1.0f, 1.0f, 1.0f, 1.0f },
        { 0.0f, 0.0f, 1.0f, 1.0f },
        { 1.0f, 0.0f, 0.0f, 1.0f }
    };

    glUseProgram(program2);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glEnableVertexAttribArray(coord2);
    glVertexAttribPointer(coord2, 2, GL_FLOAT, GL_FALSE, 0, nullptr); // по 2 числа берем короче из буфера, без нормализаций, без шага и смещения

    for (int i = 0; i < 3; i++)
    {
        glUniform4fv(color2, 1, colors[i]);
        glDrawArrays(GL_TRIANGLES, first[i], count[i]);
    }

    glDisableVertexAttribArray(coord2);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
    glUseProgram(0);
    CheckOpenGLError("DrawTask2");
}

void ReleaseTask2()
{
    glDeleteProgram(program2);
    CheckOpenGLError("ReleaseTask2");
}
