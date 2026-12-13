#include <GL/glew.h>
#include <SFML/Window.hpp>
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <iostream>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

using namespace std;

struct Vertex
{
    GLfloat x;
    GLfloat y;
    GLfloat r;
    GLfloat g;
    GLfloat b;
};

struct Color
{
    GLfloat r;
    GLfloat g;
    GLfloat b;
};

constexpr GLfloat PI = 3.14159265358979323846f;
constexpr GLfloat CIRCLE_RADIUS = 0.7f;
constexpr GLint CIRCLE_SEGMENTS = 360;
constexpr GLfloat SCALE_STEP = 0.1f;
constexpr GLfloat MIN_SCALE = 0.2f;
constexpr GLfloat MAX_SCALE = 1.4f;

const char* VertexShaderSource = R"(
    #version 330 core

    in vec2 coord;
    in vec3 vertexColor;

    uniform vec2 scale;
    uniform vec2 viewportScale;

    out vec3 interpolatedColor;

    void main() {
        vec2 position = coord * scale * viewportScale;
        gl_Position = vec4(position, 0.0, 1.0);
        interpolatedColor = vertexColor;
    }
)";

const char* FragmentShaderSource = R"(
    #version 330 core

    in vec3 interpolatedColor;

    out vec4 color;

    void main() {
        color = vec4(interpolatedColor, 1.0);
    }
)";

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

GLuint InitShader()
{
    GLuint vertexShader = CompileShader(GL_VERTEX_SHADER, VertexShaderSource);
    GLuint fragmentShader = CompileShader(GL_FRAGMENT_SHADER, FragmentShaderSource);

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

Color HSVtoRGB(GLfloat hue)
{
    GLfloat h = hue * 6.0f;
    GLint sector = static_cast<GLint>(floor(h)) % 6;
    GLfloat fraction = h - floor(h);

    switch (sector)
    {
    case 0:
        return { 1.0f, fraction, 0.0f };
    case 1:
        return { 1.0f - fraction, 1.0f, 0.0f };
    case 2:
        return { 0.0f, 1.0f, fraction };
    case 3:
        return { 0.0f, 1.0f - fraction, 1.0f };
    case 4:
        return { fraction, 0.0f, 1.0f };
    default:
        return { 1.0f, 0.0f, 1.0f - fraction };
    }
}

vector<Vertex> CreateCircle()
{
    vector<Vertex> vertices;
    vertices.reserve(CIRCLE_SEGMENTS + 2);

    vertices.push_back({ 0.0f, 0.0f, 1.0f, 1.0f, 1.0f });

    for (GLint i = 0; i <= CIRCLE_SEGMENTS; ++i)
    {
        GLfloat hue = static_cast<GLfloat>(i) / CIRCLE_SEGMENTS;
        GLfloat angle = 2.0f * PI * hue;

        if (i == CIRCLE_SEGMENTS)
            angle = 0.0f;

        Color color = HSVtoRGB(hue);

        vertices.push_back({
            CIRCLE_RADIUS * static_cast<GLfloat>(cos(angle)),
            CIRCLE_RADIUS * static_cast<GLfloat>(sin(angle)),
            color.r,
            color.g,
            color.b
            });
    }

    return vertices;
}

void InitVBO(GLuint& vao, GLuint& vbo, GLint coordAttrib, GLint colorAttrib, GLsizei& vertexCount) 
{
    vector<Vertex> vertices = CreateCircle();

    vertexCount = static_cast<GLsizei>(vertices.size());

    GL_CALL(glGenVertexArrays(1, &vao));
    GL_CALL(glGenBuffers(1, &vbo));

    GL_CALL(glBindVertexArray(vao));
    GL_CALL(glBindBuffer(GL_ARRAY_BUFFER, vbo));

    GL_CALL(glBufferData(
        GL_ARRAY_BUFFER,
        static_cast<GLsizeiptr>(vertices.size() * sizeof(Vertex)),
        vertices.data(),
        GL_STATIC_DRAW
    ));

    GL_CALL(glEnableVertexAttribArray(coordAttrib));
    GL_CALL(glVertexAttribPointer(
        coordAttrib,
        2,
        GL_FLOAT,
        GL_FALSE,
        sizeof(Vertex),
        nullptr
    ));

    GL_CALL(glEnableVertexAttribArray(colorAttrib));
    GL_CALL(glVertexAttribPointer(
        colorAttrib,
        3,
        GL_FLOAT,
        GL_FALSE,
        sizeof(Vertex),
        reinterpret_cast<const void*>(offsetof(Vertex, r))
    ));

    GL_CALL(glBindBuffer(GL_ARRAY_BUFFER, 0));
    GL_CALL(glBindVertexArray(0));
}

void Draw(
    GLuint program,
    GLuint vao,
    GLsizei vertexCount,
    GLint scaleUniform,
    GLint viewportScaleUniform,
    GLfloat scaleX,
    GLfloat scaleY,
    GLfloat viewportScaleX,
    GLfloat viewportScaleY)
{
    GL_CALL(glUseProgram(program));

    GL_CALL(glUniform2f(scaleUniform, scaleX, scaleY));
    GL_CALL(glUniform2f(viewportScaleUniform, viewportScaleX, viewportScaleY));

    GL_CALL(glBindVertexArray(vao));
    GL_CALL(glDrawArrays(GL_TRIANGLE_FAN, 0, vertexCount));
    GL_CALL(glBindVertexArray(0));

    GL_CALL(glUseProgram(0));
}

void Release(GLuint program, GLuint vao, GLuint vbo)
{
    GL_CALL(glDeleteVertexArrays(1, &vao));
    GL_CALL(glDeleteBuffers(1, &vbo));
    GL_CALL(glDeleteProgram(program));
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
            "Lab 12",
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

        GLuint program = InitShader();

        GLint coordAttrib;
        GLint colorAttrib;
        GLint scaleUniform;
        GLint viewportScaleUniform;

        GL_CALL(coordAttrib = glGetAttribLocation(program, "coord"));
        GL_CALL(colorAttrib = glGetAttribLocation(program, "vertexColor"));
        GL_CALL(scaleUniform = glGetUniformLocation(program, "scale"));
        GL_CALL(viewportScaleUniform = glGetUniformLocation(program, "viewportScale"));

        if (coordAttrib == -1)
            throw runtime_error("Attribute coord not found");

        if (colorAttrib == -1)
            throw runtime_error("Attribute vertexColor not found");

        if (scaleUniform == -1)
            throw runtime_error("Uniform scale not found");

        if (viewportScaleUniform == -1)
            throw runtime_error("Uniform viewportScale not found");

        GLuint vao = 0;
        GLuint vbo = 0;
        GLsizei vertexCount = 0;

        InitVBO(vao, vbo, coordAttrib, colorAttrib, vertexCount);

        GL_CALL(glClearColor(0.0f, 0.0f, 0.0f, 1.0f));

        GL_CALL(glViewport(
            0,
            0,
            static_cast<GLsizei>(window.getSize().x),
            static_cast<GLsizei>(window.getSize().y)
        ));

        GLfloat scaleX = 1.0f;
        GLfloat scaleY = 1.0f;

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

                if (const auto* keyPressed = event->getIf<sf::Event::KeyPressed>())
                {
                    switch (keyPressed->code)
                    {
                    case sf::Keyboard::Key::Left:
                        scaleX = max(MIN_SCALE, scaleX - SCALE_STEP);
                        break;

                    case sf::Keyboard::Key::Right:
                        scaleX = min(MAX_SCALE, scaleX + SCALE_STEP);
                        break;

                    case sf::Keyboard::Key::Down:
                        scaleY = max(MIN_SCALE, scaleY - SCALE_STEP);
                        break;

                    case sf::Keyboard::Key::Up:
                        scaleY = min(MAX_SCALE, scaleY + SCALE_STEP);
                        break;

                    default:
                        break;
                    }
                }
            }

            if (!running)
                break;

            sf::Vector2u windowSize = window.getSize();

            GLfloat viewportScaleX = 1.0f;
            GLfloat viewportScaleY = 1.0f;

            if (windowSize.x > windowSize.y)
                viewportScaleX = static_cast<GLfloat>(windowSize.y) / windowSize.x;
            else if (windowSize.y > windowSize.x)
                viewportScaleY = static_cast<GLfloat>(windowSize.x) / windowSize.y;

            GL_CALL(glClear(GL_COLOR_BUFFER_BIT));

            Draw(
                program,
                vao,
                vertexCount,
                scaleUniform,
                viewportScaleUniform,
                scaleX,
                scaleY,
                viewportScaleX,
                viewportScaleY
            );

            window.display();
        }

        Release(program, vao, vbo);

        window.close();
    }
    catch (const exception& error)
    {
        cerr << error.what() << endl;
        return 1;
    }

    return 0;
}
