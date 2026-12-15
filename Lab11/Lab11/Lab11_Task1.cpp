#include <GL/glew.h>
#include <SFML/Window.hpp>
#include <cmath>
#include <iostream>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

using namespace std;

struct Point
{
    GLfloat x;
    GLfloat y;
};

struct DrawRange
{
    GLint first;
    GLsizei count;
};

constexpr GLfloat PI = 3.14159265358979323846f;
constexpr GLint FAN_SEGMENTS = 48;
constexpr GLsizei SHAPE_COUNT = 3;

const char* VertexShaderSource = R"(
    #version 330 core

    in vec2 coord;

    void main() {
        gl_Position = vec4(coord.x, coord.y, 0.0, 1.0);
    }
)";

const char* FragmentShaderSource = R"(
    #version 330 core

    out vec4 color;

    void main() {
        color = vec4(0.0, 1.0, 0.0, 1.0);
    }
)";

vector<GLfloat> g_positions;
GLint g_shapeFirst[SHAPE_COUNT] = {};
GLsizei g_shapeCount[SHAPE_COUNT] = {};

GLuint g_geometryVao = 0;
GLuint g_geometryVbo = 0;

static GLuint g_program1 = 0;
static GLint g_coordAttrib1 = -1;

void InitTask2();
void DrawTask2(
    GLuint vao,
    GLuint vbo,
    const GLint* first,
    const GLsizei* count
);
void ReleaseTask2();

void InitTask3(
    const GLint* first,
    const GLsizei* count
);
void DrawTask3();
void ReleaseTask3();

void CheckOpenGLError(const char* operation)
{
    GLenum error = glGetError();
    if (error != GL_NO_ERROR)
        throw runtime_error(string(operation) + ": OpenGL error " + to_string(error));
}

#define GL_CALL(call) do { call; CheckOpenGLError(#call); } while (false)

GLuint CompileShader(GLenum type, const char* source)
{
    GLuint shader;

    GL_CALL(shader = glCreateShader(type));
    GL_CALL(glShaderSource(shader, 1, &source, nullptr));
    GL_CALL(glCompileShader(shader));

    GLint success;
    GL_CALL(glGetShaderiv(shader, GL_COMPILE_STATUS, &success));

    if (!success)
    {
        GLint length;
        GL_CALL(glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &length));

        vector<char> log(length > 0 ? length : 1);

        GL_CALL(glGetShaderInfoLog(shader, length, nullptr, log.data()));

        GL_CALL(glDeleteShader(shader));

        throw runtime_error(string("Shader compilation error: ") + log.data());
    }

    return shader;
}

GLuint InitShader(const char* vertexSource, const char* fragmentSource)
{
    GLuint vertexShader = CompileShader(GL_VERTEX_SHADER, vertexSource);
    GLuint fragmentShader = CompileShader(GL_FRAGMENT_SHADER, fragmentSource);

    GLuint program;

    GL_CALL(program = glCreateProgram());
    GL_CALL(glAttachShader(program, vertexShader));
    GL_CALL(glAttachShader(program, fragmentShader));
    GL_CALL(glLinkProgram(program));

    GLint success;
    GL_CALL(glGetProgramiv(program, GL_LINK_STATUS, &success));

    if (!success)
    {
        GLint length;
        GL_CALL(glGetProgramiv(program, GL_INFO_LOG_LENGTH, &length));

        vector<char> log(length > 0 ? length : 1);

        GL_CALL(glGetProgramInfoLog(program, length, nullptr, log.data()));

        GL_CALL(glDeleteProgram(program));
        GL_CALL(glDeleteShader(vertexShader));
        GL_CALL(glDeleteShader(fragmentShader));

        throw runtime_error(string("Program linking error: ") + log.data());
    }

    GL_CALL(glDetachShader(program, vertexShader));
    GL_CALL(glDetachShader(program, fragmentShader));

    GL_CALL(glDeleteShader(vertexShader));
    GL_CALL(glDeleteShader(fragmentShader));

    return program;
}

GLuint InitShader()
{
    return InitShader(VertexShaderSource, FragmentShaderSource);
}

DrawRange AddPolygon(const vector<Point>& points)
{
    GLint first = static_cast<GLint>(g_positions.size() / 2);

    for (size_t i = 1; i + 1 < points.size(); ++i)
    {
        g_positions.push_back(points[0].x);
        g_positions.push_back(points[0].y);

        g_positions.push_back(points[i].x);
        g_positions.push_back(points[i].y);

        g_positions.push_back(points[i + 1].x);
        g_positions.push_back(points[i + 1].y);
    }

    GLint last = static_cast<GLint>(g_positions.size() / 2);

    return { first, last - first };
}

DrawRange AddFan(
    GLfloat centerX,
    GLfloat centerY,
    GLfloat radiusX,
    GLfloat radiusY,
    GLint segments,
    GLfloat startAngle,
    GLfloat endAngle)
{
    GLint first = static_cast<GLint>(g_positions.size() / 2);

    for (GLint i = 0; i < segments; ++i)
    {
        GLfloat t1 = static_cast<GLfloat>(i) / segments;
        GLfloat t2 = static_cast<GLfloat>(i + 1) / segments;

        GLfloat angle1 = startAngle + (endAngle - startAngle) * t1;
        GLfloat angle2 = startAngle + (endAngle - startAngle) * t2;

        g_positions.push_back(centerX);
        g_positions.push_back(centerY);

        g_positions.push_back(centerX + radiusX * static_cast<GLfloat>(cos(angle1)));
        g_positions.push_back(centerY + radiusY * static_cast<GLfloat>(sin(angle1)));
        g_positions.push_back(centerX + radiusX * static_cast<GLfloat>(cos(angle2)));
        g_positions.push_back(centerY + radiusY * static_cast<GLfloat>(sin(angle2)));
    }

    GLint last = static_cast<GLint>(g_positions.size() / 2);

    return { first, last - first };
}

void InitGeometry()
{
    g_positions.clear();

    vector<Point> quadrilateral = {
        { -0.88f, -0.22f },
        { -0.82f,  0.22f },
        { -0.42f,  0.22f },
        { -0.36f, -0.22f }
    };

    DrawRange quadrilateralRange = AddPolygon(quadrilateral);

    DrawRange fanRange = AddFan(
        0.0f,
        -0.18f,
        0.25f,
        0.32f,
        FAN_SEGMENTS,
        35.0f * PI / 180.0f,
        145.0f * PI / 180.0f
    );

    vector<Point> pentagon;

    for (GLint i = 0; i < 5; ++i)
    {
        GLfloat angle = -PI / 2.0f + 2.0f * PI * i / 5.0f;

        pentagon.push_back({
            0.65f + 0.18f * static_cast<GLfloat>(cos(angle)),
            0.27f * static_cast<GLfloat>(sin(angle))
        });
    }

    DrawRange pentagonRange = AddPolygon(pentagon);

    g_shapeFirst[0] = quadrilateralRange.first;
    g_shapeFirst[1] = fanRange.first;
    g_shapeFirst[2] = pentagonRange.first;

    g_shapeCount[0] = quadrilateralRange.count;
    g_shapeCount[1] = fanRange.count;
    g_shapeCount[2] = pentagonRange.count;
}

void InitVBO()
{
    GL_CALL(glGenVertexArrays(1, &g_geometryVao));
    GL_CALL(glGenBuffers(1, &g_geometryVbo));

    GL_CALL(glBindVertexArray(g_geometryVao));
    GL_CALL(glBindBuffer(GL_ARRAY_BUFFER, g_geometryVbo));

    GL_CALL(glBufferData(
        GL_ARRAY_BUFFER,
        static_cast<GLsizeiptr>(g_positions.size() * sizeof(GLfloat)),
        g_positions.data(),
        GL_STATIC_DRAW
    ));

    GL_CALL(glBindBuffer(GL_ARRAY_BUFFER, 0));
    GL_CALL(glBindVertexArray(0));
}

void InitTask1()
{
    g_program1 = InitShader();

    GL_CALL(g_coordAttrib1 = glGetAttribLocation(g_program1, "coord"));

    if (g_coordAttrib1 == -1)
        throw runtime_error("Attribute coord not found in Task 1 shader");
}

void DrawTask1()
{
    GL_CALL(glUseProgram(g_program1));
    GL_CALL(glBindVertexArray(g_geometryVao));

    GL_CALL(glEnableVertexAttribArray(g_coordAttrib1));
    GL_CALL(glBindBuffer(GL_ARRAY_BUFFER, g_geometryVbo));

    GL_CALL(glVertexAttribPointer(
        g_coordAttrib1,
        2,
        GL_FLOAT,
        GL_FALSE,
        2 * sizeof(GLfloat),
        nullptr
    ));

    for (GLsizei i = 0; i < SHAPE_COUNT; ++i)
        GL_CALL(glDrawArrays(GL_TRIANGLES, g_shapeFirst[i], g_shapeCount[i]));

    GL_CALL(glBindBuffer(GL_ARRAY_BUFFER, 0));
    GL_CALL(glDisableVertexAttribArray(g_coordAttrib1));
    GL_CALL(glBindVertexArray(0));
    GL_CALL(glUseProgram(0));
}

void ReleaseTask1()
{
    GL_CALL(glDeleteVertexArrays(1, &g_geometryVao));
    GL_CALL(glDeleteBuffers(1, &g_geometryVbo));
    GL_CALL(glDeleteProgram(g_program1));
}

int main()
{
    try
    {
        sf::ContextSettings settings;

        settings.majorVersion = 3;
        settings.minorVersion = 3;
        settings.attributeFlags = sf::ContextSettings::Core;

        sf::Window window(
            sf::VideoMode({ 1200, 800 }),
            "Lab 11",
            sf::Style::Default,
            sf::State::Windowed,
            settings
        );

        if (!window.isOpen() || !window.setActive(true))
            throw runtime_error("Window initialization error");

        window.setVerticalSyncEnabled(true);

        glewExperimental = GL_TRUE;

        if (glewInit() != GLEW_OK)
            throw runtime_error("GLEW initialization error");

        GLenum glewError = glGetError();

        if (glewError != GL_NO_ERROR && glewError != GL_INVALID_ENUM)
            throw runtime_error("OpenGL initialization error");

        if (!GLEW_VERSION_3_3)
            throw runtime_error("OpenGL 3.3 is not supported");

        InitGeometry();
        InitVBO();

        InitTask1();
        //InitTask2();
        InitTask3(g_shapeFirst, g_shapeCount);

        GL_CALL(glClearColor(0.0f, 0.0f, 0.0f, 1.0f));

        GL_CALL(glViewport(
            0,
            0,
            static_cast<GLsizei>(window.getSize().x),
            static_cast<GLsizei>(window.getSize().y)
        ));

        GLint currentMode = 0;
        bool running = true;

        while (running && window.isOpen())
        {
            while (const optional event = window.pollEvent())
            {
                if (event->is<sf::Event::Closed>())
                {
                    running = false;
                    break;
                }

                if (const auto* resized = event->getIf<sf::Event::Resized>())
                {
                    GL_CALL(glViewport(
                        0,
                        0,
                        static_cast<GLsizei>(resized->size.x),
                        static_cast<GLsizei>(resized->size.y)
                    ));
                }

                if (const auto* mouseButton = event->getIf<sf::Event::MouseButtonPressed>())
                {
                    if (mouseButton->button == sf::Mouse::Button::Right || mouseButton->button == sf::Mouse::Button::Left)
                        currentMode = (currentMode + 1) % 3;
                }
            }

            if (!running)
                break;

            GL_CALL(glClear(GL_COLOR_BUFFER_BIT));

            if (currentMode == 0)
                DrawTask1();
            //else if (currentMode == 1)
            //    DrawTask2(g_geometryVao, g_geometryVbo, g_shapeFirst, g_shapeCount);
            else
                DrawTask3();

            window.display();
        }

        ReleaseTask1();
        //ReleaseTask2();
        ReleaseTask3();

        window.close();
    }
    catch (const exception& error)
    {
        cerr << error.what() << endl;
        return 1;
    }

    return 0;
}
