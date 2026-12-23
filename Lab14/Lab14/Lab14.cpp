#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <GL/glew.h>
#include <SFML/Graphics/Image.hpp>
#include <SFML/Window.hpp>
#include <SFML/System/Clock.hpp>
#include <windows.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

const char* LightShaderSource();
const char* LightingModelShaderSource();
void SetLightUniforms(GLuint program);
void SetLightingModelUniforms(GLuint program, int model);

struct Vertex
{
    sf::Vector3f position;
    sf::Vector2f texCoord;
    sf::Vector3f normal;
};

struct Object
{
    GLuint vao = 0;
    GLuint vbo = 0;
    GLuint texture = 0;
    GLsizei count = 0;
    sf::Vector3f position;
    sf::Vector3f scale;
    float rotation;
    int lightingModel;
};

size_t ParseIndex(const std::string& value, size_t count)
{
    size_t parsed = 0;
    const int index = std::stoi(value, &parsed);
    if (parsed != value.size() || index == 0)
        throw std::runtime_error("Invalid OBJ index");
    const long long result = index > 0 ? static_cast<long long>(index) - 1 : static_cast<long long>(count) + index;
    if (result < 0 || result >= static_cast<long long>(count))
        throw std::runtime_error("OBJ index out of range");
    return static_cast<size_t>(result);
}

std::vector<Vertex> LoadOBJ(const std::filesystem::path& path)
{
    std::ifstream file(path);
    if (!file) throw std::runtime_error("Cannot open OBJ: " + path.string());
    std::vector<sf::Vector3f> positions, normals;
    std::vector<sf::Vector2f> texCoords;
    std::vector<Vertex> vertices;
    std::string line;
    size_t lineNumber = 0;
    try
    {
        while (std::getline(file, line))
        {
            ++lineNumber;
            std::istringstream input(line);
            std::string type;
            input >> type;
            if (type == "v" || type == "vn")
            {
                sf::Vector3f value;
                if (!(input >> value.x >> value.y >> value.z)) throw std::runtime_error("Invalid vector");
                (type == "v" ? positions : normals).push_back(value);
            }
            else if (type == "vt")
            {
                sf::Vector2f value;
                if (!(input >> value.x >> value.y)) throw std::runtime_error("Invalid texture coordinate");
                texCoords.push_back(value);
            }
            else if (type == "f")
            {
                std::vector<Vertex> face;
                std::string token;
                while (input >> token && token[0] != '#')
                {
                    const size_t first = token.find('/');
                    const size_t second = first == std::string::npos ? std::string::npos : token.find('/', first + 1);
                    if (first == std::string::npos || second == std::string::npos ||
                        first == 0 || second == first + 1 || second + 1 == token.size())
                        throw std::runtime_error("Expected position/texture/normal indices");
                    face.push_back({ positions.at(ParseIndex(token.substr(0, first), positions.size())),
                        texCoords.at(ParseIndex(token.substr(first + 1, second - first - 1), texCoords.size())),
                        normals.at(ParseIndex(token.substr(second + 1), normals.size())) });
                }
                if (face.size() < 3) throw std::runtime_error("Invalid face");
                for (size_t i = 1; i + 1 < face.size(); ++i)
                {
                    vertices.push_back(face[0]);
                    vertices.push_back(face[i]);
                    vertices.push_back(face[i + 1]);
                }
            }
        }
        if (file.bad() || vertices.empty()) throw std::runtime_error("No readable faces");
        sf::Vector3f low = vertices.front().position, high = low;
        for (const Vertex& vertex : vertices)
        {
            const auto& p = vertex.position;
            if (!std::isfinite(p.x) || !std::isfinite(p.y) || !std::isfinite(p.z))
                throw std::runtime_error("Invalid position");
            low.x = std::min(low.x, p.x); low.y = std::min(low.y, p.y); low.z = std::min(low.z, p.z);
            high.x = std::max(high.x, p.x); high.y = std::max(high.y, p.y); high.z = std::max(high.z, p.z);
        }
        const float extent = std::max({ high.x - low.x, high.y - low.y, high.z - low.z });
        if (!(extent > 0.0f) || !std::isfinite(extent)) throw std::runtime_error("Invalid model size");
        const sf::Vector3f origin((low.x + high.x) / 2.0f, low.y, (low.z + high.z) / 2.0f);
        for (Vertex& vertex : vertices) vertex.position = (vertex.position - origin) / extent;
    }
    catch (const std::exception& error)
    {
        throw std::runtime_error(path.string() + ":" + std::to_string(lineNumber) + ": " + error.what());
    }
    return vertices;
}

GLuint CompileShader(GLenum type, const std::string& source)
{
    const GLuint shader = glCreateShader(type);
    const char* text = source.c_str();
    glShaderSource(shader, 1, &text, nullptr);
    glCompileShader(shader);
    GLint success = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success)
    {
        GLint length = 0;
        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &length);
        std::vector<char> log(static_cast<size_t>(std::max(length, 1)));
        glGetShaderInfoLog(shader, length, nullptr, log.data());
        glDeleteShader(shader);
        throw std::runtime_error(std::string("Shader compilation: ") + log.data());
    }
    return shader;
}

GLuint CreateProgram()
{
    const std::string vertexSource = R"(
#version 330 core
layout(location = 0) in vec3 position;
layout(location = 1) in vec2 texCoord;
layout(location = 2) in vec3 normal;
uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
out vec2 fragmentTexCoord;
out vec3 fragmentPosition;
out vec3 fragmentNormal;
void main()
{
    vec4 worldPosition = model * vec4(position, 1.0);
    fragmentPosition = worldPosition.xyz;
    fragmentNormal = transpose(inverse(mat3(model))) * normal;
    fragmentTexCoord = texCoord;
    gl_Position = projection * view * worldPosition;
}
)";
    const std::string fragmentSource = std::string(R"(
#version 330 core
in vec2 fragmentTexCoord;
in vec3 fragmentPosition;
in vec3 fragmentNormal;
uniform sampler2D modelTexture;
uniform vec3 viewPosition;
uniform int lightingModel;
out vec4 color;
)") + LightShaderSource() + "\n" + LightingModelShaderSource() + R"(
void main()
{
    vec4 texel = texture(modelTexture, fragmentTexCoord);
    color = vec4(shadeSurface(texel.rgb, fragmentPosition, normalize(fragmentNormal), viewPosition, lightingModel), texel.a);
}
)";
    const GLuint vertexShader = CompileShader(GL_VERTEX_SHADER, vertexSource);
    GLuint fragmentShader = 0;
    try { fragmentShader = CompileShader(GL_FRAGMENT_SHADER, fragmentSource); }
    catch (...) { glDeleteShader(vertexShader); throw; }
    const GLuint program = glCreateProgram();
    glAttachShader(program, vertexShader);
    glAttachShader(program, fragmentShader);
    glLinkProgram(program);
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);
    GLint success = 0;
    glGetProgramiv(program, GL_LINK_STATUS, &success);
    if (!success)
    {
        GLint length = 0;
        glGetProgramiv(program, GL_INFO_LOG_LENGTH, &length);
        std::vector<char> log(static_cast<size_t>(std::max(length, 1)));
        glGetProgramInfoLog(program, length, nullptr, log.data());
        glDeleteProgram(program);
        throw std::runtime_error(std::string("Shader linking: ") + log.data());
    }
    return program;
}

void LoadObject(Object& object, const std::filesystem::path& modelPath, const std::filesystem::path& texturePath)
{
    const std::vector<Vertex> vertices = LoadOBJ(modelPath);
    sf::Image image;
    if (!image.loadFromFile(texturePath)) throw std::runtime_error("Cannot load texture: " + texturePath.string());
    image.flipVertically();
    object.count = static_cast<GLsizei>(vertices.size());
    glGenVertexArrays(1, &object.vao);
    glGenBuffers(1, &object.vbo);
    glBindVertexArray(object.vao);
    glBindBuffer(GL_ARRAY_BUFFER, object.vbo);
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(vertices.size() * sizeof(Vertex)), vertices.data(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<void*>(offsetof(Vertex, position)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<void*>(offsetof(Vertex, texCoord)));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<void*>(offsetof(Vertex, normal)));
    glBindVertexArray(0);
    glGenTextures(1, &object.texture);
    glBindTexture(GL_TEXTURE_2D, object.texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, static_cast<GLsizei>(image.getSize().x),
        static_cast<GLsizei>(image.getSize().y), 0, GL_RGBA, GL_UNSIGNED_BYTE, image.getPixelsPtr());
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glGenerateMipmap(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, 0);
    if (glGetError() != GL_NO_ERROR) throw std::runtime_error("OpenGL error loading: " + modelPath.string());
}

std::filesystem::path ModelsDirectory()
{
    if (std::filesystem::exists("Models")) return "Models";
    std::vector<wchar_t> path(32768);
    const DWORD length = GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size()));
    if (length == 0 || length == path.size()) throw std::runtime_error("Cannot locate executable");
    const auto exeDirectory = std::filesystem::path(path.data()).parent_path();
    const auto models = exeDirectory / ".." / ".." / ".." / "Models";
    if (std::filesystem::exists(models)) return models;
    throw std::runtime_error("Cannot find Models directory");
}

std::array<GLfloat, 16> ModelMatrix(const Object& object)
{
    const float c = std::cos(object.rotation), s = std::sin(object.rotation);
    return { c*object.scale.x, 0, -s*object.scale.x, 0,
        0, object.scale.y, 0, 0,
        s*object.scale.z, 0, c*object.scale.z, 0,
        object.position.x, object.position.y, object.position.z, 1 };
}

int main()
{
    try
    {
        sf::ContextSettings settings;
        settings.depthBits = 24;
        settings.majorVersion = 3;
        settings.minorVersion = 3;
        settings.attributeFlags = sf::ContextSettings::Core;
        sf::Window window(sf::VideoMode({1200, 800}), "Lab 14", sf::Style::Default, sf::State::Windowed, settings);
        if (!window.isOpen() || !window.setActive(true)) throw std::runtime_error("Window initialization error");
        window.setVerticalSyncEnabled(true);
        glewExperimental = GL_TRUE;
        if (glewInit() != GLEW_OK) throw std::runtime_error("GLEW initialization error");
        glGetError();
        if (!GLEW_VERSION_3_3) throw std::runtime_error("OpenGL 3.3 is not supported");
        const GLuint program = CreateProgram();
        const auto root = ModelsDirectory();
        std::array<Object, 6> objects = {};
        struct Setup { const char* obj; const char* texture; sf::Vector3f position; sf::Vector3f scale; float rotation; int model; };
        const Setup setup[] = {
            {"stylized_treasure_chest/stylized_treasure_chest.obj", "stylized_treasure_chest/texture_19.png", {0, 0, 0}, {2.3f, 2.3f, 2.3f}, 0, 0},
            {"stylized_wooden_barrel/stylized_wooden_barrel.obj", "stylized_wooden_barrel/texture_316.png", {-2.0f, 0, -0.2f}, {1.5f, 1.5f, 1.5f}, 0, 1},
            {"lowpoly_lantern/lowpoly_lantern.obj", "lowpoly_lantern/texture_604.png", {1.8f, 0, -0.15f}, {1.35f, 1.35f, 1.35f}, 0, 2},
            {"pirate_bottle/pirate_bottle.obj", "pirate_bottle/texture_19.png", {-1.25f, 0, 1.65f}, {0.9f, 0.9f, 0.9f}, 0, 0},
            {"ancient_scroll_map/ancient_scroll_map.obj", "ancient_scroll_map/texture_995.png", {0.2f, 0.02f, 1.8f}, {1.45f, 1.45f, 1.45f}, -0.2f, 1},
            {"pirate_cutlass/pirate_cutlass.obj", "pirate_cutlass/texture_872.png", {1.8f, 0.03f, 1.55f}, {1.8f, 1.8f, 1.8f}, -0.65f, 2}
        };
        try
        {
            for (size_t i = 0; i < objects.size(); ++i)
            {
                objects[i].position = setup[i].position;
                objects[i].scale = setup[i].scale;
                objects[i].rotation = setup[i].rotation;
                objects[i].lightingModel = setup[i].model;
                LoadObject(objects[i], root / setup[i].obj, root / setup[i].texture);
            }
            glEnable(GL_DEPTH_TEST);
            glClearColor(0.18f, 0.20f, 0.23f, 1.0f);
            sf::Vector3f camera(0, 4.0f, 7.0f);
            float pitch = -0.48f, yaw = 0;
            sf::Clock clock;
            bool running = true;
            while (running && window.isOpen())
            {
                const float dt = std::min(clock.restart().asSeconds(), 0.1f);
                while (const auto event = window.pollEvent())
                {
                    if (event->is<sf::Event::Closed>()) running = false;
                    if (const auto* key = event->getIf<sf::Event::KeyPressed>())
                        if (key->code == sf::Keyboard::Key::R) { camera = {0, 4.0f, 7.0f}; pitch = -0.48f; yaw = 0; }
                }
                if (!running) break;
                const auto size = window.getSize();
                if (size.x == 0 || size.y == 0) continue;
                using sf::Keyboard::Key;
                if (window.hasFocus())
                {
                    if (sf::Keyboard::isKeyPressed(Key::Left)) yaw -= 1.5f * dt;
                    if (sf::Keyboard::isKeyPressed(Key::Right)) yaw += 1.5f * dt;
                    if (sf::Keyboard::isKeyPressed(Key::Up)) pitch += 1.5f * dt;
                    if (sf::Keyboard::isKeyPressed(Key::Down)) pitch -= 1.5f * dt;
                }
                pitch = std::clamp(pitch, -1.55f, 1.55f);
                const sf::Vector3f front(std::sin(yaw)*std::cos(pitch), std::sin(pitch), -std::cos(yaw)*std::cos(pitch));
                const sf::Vector3f right = front.cross({0, 1, 0}).normalized();
                const sf::Vector3f up = right.cross(front);
                if (window.hasFocus())
                {
                    if (sf::Keyboard::isKeyPressed(Key::W)) camera += front * (3.0f * dt);
                    if (sf::Keyboard::isKeyPressed(Key::S)) camera -= front * (3.0f * dt);
                    if (sf::Keyboard::isKeyPressed(Key::A)) camera -= right * (3.0f * dt);
                    if (sf::Keyboard::isKeyPressed(Key::D)) camera += right * (3.0f * dt);
                    if (sf::Keyboard::isKeyPressed(Key::Q)) camera.y -= 3.0f * dt;
                    if (sf::Keyboard::isKeyPressed(Key::E)) camera.y += 3.0f * dt;
                }
                const GLfloat view[] = {right.x, up.x, -front.x, 0, right.y, up.y, -front.y, 0,
                    right.z, up.z, -front.z, 0, -right.dot(camera), -up.dot(camera), front.dot(camera), 1};
                const float aspect = static_cast<float>(size.x) / size.y;
                const float f = 1.0f / std::tan(45.0f * 3.14159265f / 360.0f);
                const float nearPlane = 0.1f, farPlane = 100.0f;
                const GLfloat projection[] = {f/aspect, 0, 0, 0, 0, f, 0, 0, 0, 0,
                    (farPlane+nearPlane)/(nearPlane-farPlane), -1, 0, 0,
                    2*farPlane*nearPlane/(nearPlane-farPlane), 0};
                glViewport(0, 0, static_cast<GLsizei>(size.x), static_cast<GLsizei>(size.y));
                glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
                glUseProgram(program);
                glUniformMatrix4fv(glGetUniformLocation(program, "view"), 1, GL_FALSE, view);
                glUniformMatrix4fv(glGetUniformLocation(program, "projection"), 1, GL_FALSE, projection);
                glUniform3f(glGetUniformLocation(program, "viewPosition"), camera.x, camera.y, camera.z);
                glUniform1i(glGetUniformLocation(program, "modelTexture"), 0);
                SetLightUniforms(program);
                for (const Object& object : objects)
                {
                    const auto model = ModelMatrix(object);
                    glUniformMatrix4fv(glGetUniformLocation(program, "model"), 1, GL_FALSE, model.data());
                    SetLightingModelUniforms(program, object.lightingModel);
                    glActiveTexture(GL_TEXTURE0);
                    glBindTexture(GL_TEXTURE_2D, object.texture);
                    glBindVertexArray(object.vao);
                    glDrawArrays(GL_TRIANGLES, 0, object.count);
                }
                window.display();
            }
        }
        catch (...)
        {
            for (const auto& object : objects) { glDeleteBuffers(1, &object.vbo); glDeleteVertexArrays(1, &object.vao); glDeleteTextures(1, &object.texture); }
            glDeleteProgram(program);
            throw;
        }
        if (!window.setActive(true)) throw std::runtime_error("Cannot activate OpenGL context for cleanup");
        for (const auto& object : objects) { glDeleteBuffers(1, &object.vbo); glDeleteVertexArrays(1, &object.vao); glDeleteTextures(1, &object.texture); }
        glDeleteProgram(program);
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << std::endl;
        return 1;
    }
    return 0;
}
