#include <GL/glew.h>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <vector>

using namespace std;

extern vector<GLfloat> g_positions;

void CheckOpenGLError(const char* operation);
GLuint InitShader(const char* vertexSource, const char* fragmentSource);

#define GL_CALL(call) do { call; CheckOpenGLError(#call); } while (false)

constexpr GLfloat TASK3_PI = 3.14159265358979323846f;
constexpr GLsizei TASK3_SHAPE_COUNT = 3;
constexpr GLsizei TASK3_FAN_SEGMENTS = 48;

struct ColoredVertex
{
    GLfloat x;
    GLfloat y;
    GLfloat r;
    GLfloat g;
    GLfloat b;
};

static GLuint g_program3 = 0;
static GLuint g_vao3 = 0;
static GLuint g_vbo3 = 0;
static GLint g_coordAttrib3 = -1;
static GLint g_colorAttrib3 = -1;
static GLint g_first3[TASK3_SHAPE_COUNT] = {};
static GLsizei g_count3[TASK3_SHAPE_COUNT] = {};

const char* Task3VertexShaderSource = R"(
    #version 330 core

    in vec2 coord;
    in vec3 vertexColor;

    out vec3 interpolatedColor;

    void main() {
        gl_Position = vec4(coord.x, coord.y, 0.0, 1.0);
        interpolatedColor = vertexColor;
    }
)";

const char* Task3FragmentShaderSource = R"(
    #version 330 core

    in vec3 interpolatedColor;

    out vec4 color;

    void main() {
        color = vec4(interpolatedColor, 1.0);
    }
)";

void AddColoredVertex(
    vector<ColoredVertex>& vertices,
    GLint positionIndex,
    const GLfloat color[3])
{
    vertices.push_back({
        g_positions[positionIndex * 2],
        g_positions[positionIndex * 2 + 1],
        color[0],
        color[1],
        color[2]
    });
}

void GetFanColor(GLfloat t, GLfloat color[3]) // t показывает положение вдоль дуги (0.0 - начало, 1.0 - конец)
{
    GLfloat angle = 2.0f * TASK3_PI * t;

    color[0] = 0.5f + 0.5f * static_cast<GLfloat>(cos(angle)); //чтобы преобразовать (-1,1) в (0,1)
    color[1] = 0.5f + 0.5f * static_cast<GLfloat>(cos(angle - 2.0f * TASK3_PI / 3.0f));
    color[2] = 0.5f + 0.5f * static_cast<GLfloat>(cos(angle - 4.0f * TASK3_PI / 3.0f));
}

void InitTask3(const GLint* first, const GLsizei* count)
{
    g_program3 = InitShader(Task3VertexShaderSource, Task3FragmentShaderSource);

    GL_CALL(g_coordAttrib3 = glGetAttribLocation(g_program3, "coord"));
    GL_CALL(g_colorAttrib3 = glGetAttribLocation(g_program3, "vertexColor"));

    if (g_coordAttrib3 == -1)
        throw runtime_error("Attribute coord not found in Task 3 shader");

    if (g_colorAttrib3 == -1)
        throw runtime_error("Attribute vertexColor not found in Task 3 shader");

    vector<ColoredVertex> vertices;
    vertices.reserve(g_positions.size() / 2);

    const GLfloat quadrilateralColors[4][3] = {
        { 1.0f, 0.0f, 0.0f },
        { 0.0f, 1.0f, 0.0f },
        { 0.0f, 0.0f, 1.0f },
        { 1.0f, 1.0f, 0.0f }
    };

    const GLint quadrilateralMap[6] = { 0, 1, 2, 0, 2, 3 };

    for (GLsizei i = 0; i < count[0]; ++i) //идёт по номерам вершин четырёхугольника
    {
        GLint colorIndex = quadrilateralMap[i];
        AddColoredVertex(vertices, first[0] + i, quadrilateralColors[colorIndex]);
    }

    const GLfloat centerColor[3] = { 0.05f, 0.05f, 0.2f };

    for (GLsizei i = 0; i < TASK3_FAN_SEGMENTS; ++i)
    {
        GLfloat firstColor[3];
        GLfloat secondColor[3];

        GetFanColor(static_cast<GLfloat>(i) / TASK3_FAN_SEGMENTS, firstColor); //i /48
        GetFanColor(static_cast<GLfloat>(i + 1) / TASK3_FAN_SEGMENTS, secondColor);

        GLint vertexIndex = first[1] + i * 3;

        AddColoredVertex(vertices, vertexIndex, centerColor);
        AddColoredVertex(vertices, vertexIndex + 1, firstColor);
        AddColoredVertex(vertices, vertexIndex + 2, secondColor);
    }

    const GLfloat pentagonColors[5][3] = {
        { 1.0f, 0.0f, 0.0f },
        { 1.0f, 0.5f, 0.0f },
        { 0.0f, 1.0f, 0.0f },
        { 0.0f, 0.5f, 1.0f },
        { 0.8f, 0.0f, 1.0f }
    };

    const GLint pentagonMap[9] = { 0, 1, 2, 0, 2, 3, 0, 3, 4 };

    for (GLsizei i = 0; i < count[2]; ++i)
    {
        GLint colorIndex = pentagonMap[i];
        AddColoredVertex(vertices, first[2] + i, pentagonColors[colorIndex]);
    }

    for (GLsizei i = 0; i < TASK3_SHAPE_COUNT; ++i)
    {
        g_first3[i] = first[i];
        g_count3[i] = count[i];
    }

    GL_CALL(glGenVertexArrays(1, &g_vao3));
    GL_CALL(glGenBuffers(1, &g_vbo3));

    GL_CALL(glBindVertexArray(g_vao3));
    GL_CALL(glBindBuffer(GL_ARRAY_BUFFER, g_vbo3));

    GL_CALL(glBufferData( //льём данные
        GL_ARRAY_BUFFER,
        static_cast<GLsizeiptr>(vertices.size() * sizeof(ColoredVertex)),
        vertices.data(),
        GL_STATIC_DRAW
    ));

    GL_CALL(glBindBuffer(GL_ARRAY_BUFFER, 0));
    GL_CALL(glBindVertexArray(0));
}

void DrawTask3()
{
    GL_CALL(glUseProgram(g_program3));
    GL_CALL(glBindVertexArray(g_vao3));

    GL_CALL(glEnableVertexAttribArray(g_coordAttrib3));
    GL_CALL(glEnableVertexAttribArray(g_colorAttrib3));

    GL_CALL(glBindBuffer(GL_ARRAY_BUFFER, g_vbo3));

    GL_CALL(glVertexAttribPointer(
        g_coordAttrib3,
        2,
        GL_FLOAT,
        GL_FALSE,
        sizeof(ColoredVertex),
        nullptr
    ));

    GL_CALL(glVertexAttribPointer(
        g_colorAttrib3,
        3,
        GL_FLOAT,
        GL_FALSE,
        sizeof(ColoredVertex),
        reinterpret_cast<const void*>(offsetof(ColoredVertex, r))
    ));

    for (GLsizei i = 0; i < TASK3_SHAPE_COUNT; ++i)
        GL_CALL(glDrawArrays(GL_TRIANGLES, g_first3[i], g_count3[i]));

    GL_CALL(glBindBuffer(GL_ARRAY_BUFFER, 0));

    GL_CALL(glDisableVertexAttribArray(g_coordAttrib3));
    GL_CALL(glDisableVertexAttribArray(g_colorAttrib3));

    GL_CALL(glBindVertexArray(0));
    GL_CALL(glUseProgram(0));
}

void ReleaseTask3()
{
    GL_CALL(glDeleteVertexArrays(1, &g_vao3));
    GL_CALL(glDeleteBuffers(1, &g_vbo3));
    GL_CALL(glDeleteProgram(g_program3));
}
