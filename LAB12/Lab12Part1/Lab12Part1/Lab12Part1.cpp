#include <GL/glew.h>
#include <SFML/Window.hpp>
#include <SFML/System/Clock.hpp>
#include <algorithm>
#include <cstddef>
#include <iostream>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

using namespace std;

struct Vertex
{
    GLfloat x, y, z;
    GLfloat r, g, b;
    GLfloat u, v;
};

const Vertex vertices[] = {
    {-0.75f, 0.0f,-0.3f, 1, 0, 0, 0, 0 },
    { 0.45f, 0.72f,-0.3f, 0, 0, 1, 1, 0 },
    { 0.20f, 0.0f, 0.65f, 1, 1, 1, 0.5f, 1 },

    { 0.45f, 0.72f,-0.3f, 0, 0, 1, 0, 0 },
    { 0.45f,-0.72f,-0.3f, 0, 1, 0, 1, 0 },
    { 0.20f, 0.0f, 0.65f, 1, 1, 1, 0.5f, 1 },

    { 0.45f,-0.72f,-0.3f, 0, 1, 0, 0, 0 },
    {-0.75f, 0.0f,-0.3f, 1, 0, 0, 1, 0 },
    { 0.20f, 0.0f, 0.65f, 1, 1, 1, 0.5f, 1 },

    {-0.75f, 0.0f,-0.3f, 1, 0, 0, 0, 0 },
    { 0.45f,-0.72f,-0.3f, 0, 1, 0, 0.5f, 1 },
    { 0.45f, 0.72f,-0.3f, 0, 0, 1, 1, 0 }
};

const char* vertexSource = R"(
    #version 330 core
    layout(location = 0) in vec3 coord;
    layout(location = 1) in vec3 vertexColor;
    layout(location = 2) in vec2 texCoord;

    uniform vec3 offset;
    uniform float aspect;
    out vec3 interpolatedColor;
    out vec2 uv;

    void main() {
        // Координаты уже задают нужный поворот к наблюдателю.
        vec3 p = coord + offset;
        p.z -= 3.0;

        // Перспективная проекция: near = 0.1, far = 20, FOV около 53 градусов
        gl_Position = vec4(2.0 * p.x / aspect, 2.0 * p.y,
                           -1.01005 * p.z - 0.201005, -p.z);
        interpolatedColor = vertexColor;
        uv = texCoord;
    }
)";

const char* fragmentSource = R"(
    #version 330 core
    in vec3 interpolatedColor;
    in vec2 uv;
    uniform sampler2D whiteTexture;
    out vec4 color;

    void main() {
        color = texture(whiteTexture, uv) * vec4(interpolatedColor, 1.0);
    }
)";

GLuint CompileShader(GLenum type, const char* source)
{
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);
    GLint success = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success)
    {
        GLint length = 0;
        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &length);
        vector<char> log(max(length, 1));
        glGetShaderInfoLog(shader, length, nullptr, log.data());
        glDeleteShader(shader);
        throw runtime_error(string("Shader compilation error: ") + log.data());
    }
    return shader;
}

GLuint InitShader()
{
    GLuint vertex = CompileShader(GL_VERTEX_SHADER, vertexSource);
    GLuint fragment = CompileShader(GL_FRAGMENT_SHADER, fragmentSource);
    GLuint program = glCreateProgram();
    glAttachShader(program, vertex);
    glAttachShader(program, fragment);
    glLinkProgram(program);
    GLint success = GL_FALSE;
    glGetProgramiv(program, GL_LINK_STATUS, &success);
    if (!success)
    {
        GLint length = 0;
        glGetProgramiv(program, GL_INFO_LOG_LENGTH, &length);
        vector<char> log(max(length, 1));
        glGetProgramInfoLog(program, length, nullptr, log.data());
        glDeleteShader(vertex);
        glDeleteShader(fragment);
        glDeleteProgram(program);
        throw runtime_error(string("Shader linking error: ") + log.data());
    }
    glDeleteShader(vertex);
    glDeleteShader(fragment);
    return program;
}

int main()
{
    try
    {
        sf::ContextSettings settings;
        settings.majorVersion = 3;
        settings.minorVersion = 3;
        settings.attributeFlags = sf::ContextSettings::Core;
        settings.depthBits = 24;
        sf::Window window(sf::VideoMode({ 1000, 800 }), "Gradient tetrahedron",
                          sf::Style::Default, sf::State::Windowed, settings);
        if (!window.isOpen() || !window.setActive(true))
            throw runtime_error("Window initialization error");
        window.setVerticalSyncEnabled(true);

        glewExperimental = GL_TRUE;
        if (glewInit() != GLEW_OK)
            throw runtime_error("GLEW initialization error");
        glGetError();
        if (!GLEW_VERSION_3_3)
            throw runtime_error("OpenGL 3.3 is not supported");

        GLuint program = InitShader();
        GLint offsetLocation = glGetUniformLocation(program, "offset");
        GLint aspectLocation = glGetUniformLocation(program, "aspect");
        GLint textureLocation = glGetUniformLocation(program, "whiteTexture");
        if (offsetLocation < 0 || aspectLocation < 0 || textureLocation < 0)
            throw runtime_error("Shader uniform not found");

        GLuint vao = 0, vbo = 0, texture = 0;
        glGenVertexArrays(1, &vao);
        glGenBuffers(1, &vbo);
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                              reinterpret_cast<const void*>(offsetof(Vertex, x)));
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                              reinterpret_cast<const void*>(offsetof(Vertex, r)));
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                              reinterpret_cast<const void*>(offsetof(Vertex, u)));
        glEnableVertexAttribArray(0);
        glEnableVertexAttribArray(1);
        glEnableVertexAttribArray(2);
        glBindVertexArray(0);
        glBindBuffer(GL_ARRAY_BUFFER, 0);

        const unsigned char white[] = { 255, 255, 255, 255 };
        glGenTextures(1, &texture);
        glBindTexture(GL_TEXTURE_2D, texture);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, white);
        glEnable(GL_DEPTH_TEST);
        glClearColor(0, 0, 0, 1);

        float x = 0, y = 0, z = 0;
        sf::Clock clock;
        bool running = true;
        while (running && window.isOpen())
        {
            while (const optional event = window.pollEvent())
            {
                if (event->is<sf::Event::Closed>())
                    running = false;
            }
            if (!running)
                break;

            float delta = min(clock.restart().asSeconds(), 0.05f);
            float step = 1.0f * delta;
            if (window.hasFocus())
            {
                if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Left))  x -= step;
                if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Right)) x += step;
                if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Up))    y += step;
                if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Down))  y -= step;
                if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Q))     z += step;
                if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::E))     z -= step;
            }
            x = clamp(x, -2.0f, 2.0f);
            y = clamp(y, -2.0f, 2.0f);
            z = clamp(z, -3.0f, 1.2f);

            auto size = window.getSize();
            if (size.x == 0 || size.y == 0)
                continue;
            glViewport(0, 0, static_cast<GLsizei>(size.x), static_cast<GLsizei>(size.y));
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
            glUseProgram(program);
            glUniform3f(offsetLocation, x, y, z);
            glUniform1f(aspectLocation, static_cast<float>(size.x) / size.y);
            glUniform1i(textureLocation, 0);
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, texture);
            glBindVertexArray(vao);
            glDrawArrays(GL_TRIANGLES, 0, 12);
            glBindVertexArray(0);
            window.display();
        }

        glDeleteTextures(1, &texture);
        glDeleteBuffers(1, &vbo);
        glDeleteVertexArrays(1, &vao);
        glDeleteProgram(program);
        window.close();
    }
    catch (const exception& error)
    {
        cerr << error.what() << endl;
        return 1;
    }
    return 0;
}
