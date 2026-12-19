#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <GL/glew.h>
#include <windows.h>
#include <commdlg.h>
#include <SFML/Graphics/Image.hpp>
#include <SFML/Window.hpp>
#include <SFML/System/Clock.hpp>
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace std;

struct Point
{
    GLfloat x;
    GLfloat y;
    GLfloat z;
};

struct TexCoord
{
    GLfloat u;
    GLfloat v;
};

struct Vertex
{
    Point coord;
    TexCoord texCoord;
};

constexpr GLsizei MODEL_COUNT = 6;

const char* VertexShaderSource = R"(
    #version 330 core

    in vec3 coord;
    in vec2 texCoord;

    uniform mat4 models[6];
    uniform mat4 view;
    uniform mat4 projection;

    out vec2 interpolatedTexCoord;

    void main() {
        gl_Position = projection * view * models[gl_InstanceID] * vec4(coord, 1.0);
        interpolatedTexCoord = texCoord;
    }
)";

const char* FragmentShaderSource = R"(
    #version 330 core

    in vec2 interpolatedTexCoord;

    uniform sampler2D modelTexture;

    out vec4 color;

    void main() {
        color = texture(modelTexture, interpolatedTexCoord);
    }
)";

//шаблоны
void UpdateTask3(GLfloat elapsedTime, GLfloat (*modelMatrices)[16], GLsizei modelCount);
void HandleTask4Event(const sf::Event& event);
void UpdateTask4(sf::Window& window, GLfloat deltaTime, GLfloat* view, GLfloat* projection);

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

size_t ParseIndex(const string& value, size_t count)
{
    size_t parsed = 0;
    int index = stoi(value, &parsed);

    if (parsed != value.size() || index == 0)
        throw runtime_error("Invalid OBJ index");

    if (index > 0)
    {
        size_t result = static_cast<size_t>(index - 1);

        if (result >= count)
            throw runtime_error("OBJ index out of range");

        return result;
    }

    size_t distance = static_cast<size_t>(-static_cast<long long>(index));

    if (distance > count)
        throw runtime_error("OBJ index out of range");

    return count - distance;
}

Vertex ParseFaceVertex(const string& token, const vector<Point>& points, const vector<TexCoord>& texCoords)
{
    size_t firstSlash = token.find('/');

    if (firstSlash == string::npos)
        throw runtime_error("OBJ texture coordinate not found");

    size_t secondSlash = token.find('/', firstSlash + 1);

    string pointIndex = token.substr(0, firstSlash);
    string texIndex = token.substr(firstSlash + 1, secondSlash == string::npos ? string::npos : secondSlash - firstSlash - 1);

    if (pointIndex.empty() || texIndex.empty())
        throw runtime_error("Invalid OBJ face");

    return { points[ParseIndex(pointIndex, points.size())], texCoords[ParseIndex(texIndex, texCoords.size())] };
}

vector<Vertex> LoadOBJ(const filesystem::path& fileName)
{
    ifstream file(fileName);

    if (!file)
        throw runtime_error("Cannot open OBJ file");

    vector<Point> points;
    vector<TexCoord> texCoords;
    vector<Vertex> vertices;

    string line;

    while (getline(file, line))
    {
        istringstream stream(line);
        string type;

        stream >> type;

        if (type == "v")
        {
            Point point;

            if (!(stream >> point.x >> point.y >> point.z))
                throw runtime_error("Invalid OBJ vertex");

            points.push_back(point);
        }
        else if (type == "vt")
        {
            TexCoord texCoord;

            if (!(stream >> texCoord.u >> texCoord.v))
                throw runtime_error("Invalid OBJ texture coordinate");

            texCoords.push_back(texCoord);
        }
        else if (type == "f")
        {
            vector<Vertex> face;
            string token;

            while (stream >> token)
            {
                if (token[0] == '#')
                    break;

                face.push_back(ParseFaceVertex(token, points, texCoords));
            }

            if (face.size() < 3)
                throw runtime_error("Invalid OBJ polygon");

            for (size_t i = 1; i + 1 < face.size(); ++i)
            {
                vertices.push_back(face[0]);
                vertices.push_back(face[i]);
                vertices.push_back(face[i + 1]);
            }
        }
    }

    if (file.bad() || vertices.empty())
        throw runtime_error("Cannot read OBJ polygons");

    return vertices;
}

void NormalizeModel(vector<Vertex>& vertices)
{
    Point low = vertices.front().coord;
    Point high = low;

    for (const Vertex& vertex : vertices)
    {
        const Point& p = vertex.coord;

        if (!isfinite(p.x) || !isfinite(p.y) || !isfinite(p.z))
            throw runtime_error("Invalid model coordinates");

        low.x = min(low.x, p.x);
        low.y = min(low.y, p.y);
        low.z = min(low.z, p.z);

        high.x = max(high.x, p.x);
        high.y = max(high.y, p.y);
        high.z = max(high.z, p.z);
    }

    double size = max({
        static_cast<double>(high.x) - low.x,
        static_cast<double>(high.y) - low.y,
        static_cast<double>(high.z) - low.z
    });

    if (size <= 0.0)
        throw runtime_error("Invalid model size");

    double cx = (static_cast<double>(low.x) + high.x) / 2.0;
    double cy = (static_cast<double>(low.y) + high.y) / 2.0;
    double cz = (static_cast<double>(low.z) + high.z) / 2.0;

    double scale = 1.75 / size;

    for (Vertex& vertex : vertices)
    {
        vertex.coord.x = static_cast<GLfloat>((vertex.coord.x - cx) * scale);
        vertex.coord.y = static_cast<GLfloat>((vertex.coord.y - cy) * scale);
        vertex.coord.z = static_cast<GLfloat>((vertex.coord.z - cz) * scale);
    }
}

void InitTexture(const filesystem::path& fileName, GLuint& texture)
{
    sf::Image image;

    if (!image.loadFromFile(fileName))
        throw runtime_error("Cannot load texture");

    image.flipVertically();

    GL_CALL(glGenTextures(1, &texture));
    GL_CALL(glBindTexture(GL_TEXTURE_2D, texture));

    GL_CALL(glTexImage2D(
        GL_TEXTURE_2D,
        0,
        GL_RGBA8,
        static_cast<GLsizei>(image.getSize().x),
        static_cast<GLsizei>(image.getSize().y),
        0,
        GL_RGBA,
        GL_UNSIGNED_BYTE,
        image.getPixelsPtr()
    ));

    GL_CALL(glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT));
    GL_CALL(glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT));
    GL_CALL(glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR));
    GL_CALL(glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR));
    GL_CALL(glGenerateMipmap(GL_TEXTURE_2D));

    GL_CALL(glBindTexture(GL_TEXTURE_2D, 0));
}

void InitVBO(
    const filesystem::path& fileName,
    GLuint& vao,
    GLuint& vbo,
    GLint coordAttrib,
    GLint texCoordAttrib,
    GLsizei& vertexCount)
{
    vector<Vertex> vertices = LoadOBJ(fileName);
    NormalizeModel(vertices);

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
        3,
        GL_FLOAT,
        GL_FALSE,
        sizeof(Vertex),
        reinterpret_cast<const void*>(offsetof(Vertex, coord))
    ));

    GL_CALL(glEnableVertexAttribArray(texCoordAttrib));
    GL_CALL(glVertexAttribPointer(
        texCoordAttrib,
        2,
        GL_FLOAT,
        GL_FALSE,
        sizeof(Vertex),
        reinterpret_cast<const void*>(offsetof(Vertex, texCoord))
    ));

    GL_CALL(glBindBuffer(GL_ARRAY_BUFFER, 0));
    GL_CALL(glBindVertexArray(0));
}

void ReleaseModel(GLuint vao, GLuint vbo, GLuint texture)
{
    GL_CALL(glDeleteVertexArrays(1, &vao));
    GL_CALL(glDeleteBuffers(1, &vbo));
    GL_CALL(glDeleteTextures(1, &texture));
}

void LoadModel(
    const filesystem::path& modelPath,
    const filesystem::path& texturePath,
    GLuint& vao,
    GLuint& vbo,
    GLuint& texture,
    GLsizei& vertexCount,
    GLint coordAttrib,
    GLint texCoordAttrib)
{
    GLuint newVao = 0;
    GLuint newVbo = 0;
    GLuint newTexture = 0;
    GLsizei newCount = 0;

    try
    {
        InitVBO(modelPath, newVao, newVbo, coordAttrib, texCoordAttrib, newCount);
        InitTexture(texturePath, newTexture);
    }
    catch (...)
    {
        ReleaseModel(newVao, newVbo, newTexture);
        throw;
    }

    ReleaseModel(vao, vbo, texture);

    vao = newVao;
    vbo = newVbo;
    texture = newTexture;
    vertexCount = newCount;
}

optional<filesystem::path> SelectFile(
    sf::Window& window,
    const wchar_t* title,
    const wchar_t* filter)
{
    wchar_t filename[32768] = {};

    OPENFILENAMEW ofn = {};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = window.getNativeHandle();
    ofn.lpstrTitle = title;
    ofn.lpstrFilter = filter;
    ofn.lpstrFile = filename;
    ofn.nMaxFile = 32768;
    ofn.Flags = OFN_EXPLORER | OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR;

    if (GetOpenFileNameW(&ofn))
        return filesystem::path(filename);

    return nullopt;
}

void ReloadModel(
    sf::Window& window,
    GLuint& vao,
    GLuint& vbo,
    GLuint& texture,
    GLsizei& vertexCount,
    GLint coordAttrib,
    GLint texCoordAttrib)
{
    auto modelPath = SelectFile(
        window,
        L"Select OBJ model",
        L"OBJ models (*.obj)\0*.obj\0\0"
    );

    if (!modelPath)
        return;

    auto texturePath = SelectFile(
        window,
        L"Select texture",
        L"Image files (*.png;*.jpg;*.jpeg;*.bmp)\0*.png;*.jpg;*.jpeg;*.bmp\0\0"
    );

    if (!texturePath)
        return;

    if (!window.isOpen() || !window.setActive(true))
        throw runtime_error("Cannot activate OpenGL context");

    LoadModel(
        *modelPath, *texturePath, vao, vbo, texture,
        vertexCount, coordAttrib, texCoordAttrib
    );
}

void InitModels(GLfloat (*modelMatrices)[16])
{
    for (GLsizei i = 0; i < MODEL_COUNT; ++i)
    {
        GLfloat* matrix = modelMatrices[i];

        for (GLint j = 0; j < 16; ++j)
            matrix[j] = 0.0f;

        matrix[0] = 1.0f;
        matrix[5] = 1.0f;
        matrix[10] = 1.0f;
        matrix[15] = 1.0f;

        matrix[12] = (static_cast<GLfloat>(i % 3) - 1.0f) * 2.4f;
        matrix[13] = i < 3 ? 1.15f : -1.15f;
    }
}

void Draw(
    GLuint program,
    GLuint vao,
    GLuint texture,
    GLsizei vertexCount,
    GLint modelUniform,
    GLint viewUniform,
    GLint projectionUniform,
    GLint textureUniform,
    const GLfloat (*modelMatrices)[16],
    const GLfloat* view,
    const GLfloat* projection)
{
    GL_CALL(glUseProgram(program));

    GL_CALL(glUniformMatrix4fv(viewUniform, 1, GL_FALSE, view));
    GL_CALL(glUniformMatrix4fv(projectionUniform, 1, GL_FALSE, projection));

    GL_CALL(glActiveTexture(GL_TEXTURE0));
    GL_CALL(glBindTexture(GL_TEXTURE_2D, texture));
    GL_CALL(glUniform1i(textureUniform, 0));

    GL_CALL(glBindVertexArray(vao));

    GL_CALL(glUniformMatrix4fv(modelUniform, MODEL_COUNT, GL_FALSE, &modelMatrices[0][0]));

    GL_CALL(glDrawArraysInstanced(GL_TRIANGLES, 0, vertexCount, MODEL_COUNT));

    GL_CALL(glBindVertexArray(0));
    GL_CALL(glBindTexture(GL_TEXTURE_2D, 0));
    GL_CALL(glUseProgram(0));
}

void Release(GLuint program, GLuint vao, GLuint vbo, GLuint texture)
{
    ReleaseModel(vao, vbo, texture);
    GL_CALL(glDeleteProgram(program));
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

        sf::Window window(
            sf::VideoMode({ 1200, 800 }),
            "Lab 13",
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
        GLint texCoordAttrib;
        GLint modelUniform;
        GLint viewUniform;
        GLint projectionUniform;
        GLint textureUniform;

        GL_CALL(coordAttrib = glGetAttribLocation(program, "coord"));
        GL_CALL(texCoordAttrib = glGetAttribLocation(program, "texCoord"));
        GL_CALL(modelUniform = glGetUniformLocation(program, "models[0]"));
        GL_CALL(viewUniform = glGetUniformLocation(program, "view"));
        GL_CALL(projectionUniform = glGetUniformLocation(program, "projection"));
        GL_CALL(textureUniform = glGetUniformLocation(program, "modelTexture"));

        if (coordAttrib == -1 || texCoordAttrib == -1 ||
            modelUniform == -1 || viewUniform == -1 ||
            projectionUniform == -1 || textureUniform == -1)
            throw runtime_error("Shader variable not found");

        GLuint vao = 0;
        GLuint vbo = 0;
        GLsizei vertexCount = 0;

        GLuint texture = 0;

        LoadModel(
            "assets/model.obj", "assets/texture.png", vao, vbo, texture,
            vertexCount, coordAttrib, texCoordAttrib
        );

        GLfloat staticMatrices[MODEL_COUNT][16];
        GLfloat orbitMatrices[MODEL_COUNT][16];
        GLfloat view[16] = {};
        GLfloat projection[16] = {};

        InitModels(staticMatrices);
        InitModels(orbitMatrices);

        GL_CALL(glEnable(GL_DEPTH_TEST));
        GL_CALL(glClearColor(0.5f, 0.5f, 0.5f, 1.0f));
        GL_CALL(glViewport(
            0, 0,
            static_cast<GLsizei>(window.getSize().x),
            static_cast<GLsizei>(window.getSize().y)
        ));

        sf::Clock clock;
        GLfloat elapsedTime = 0.0f;
        GLint currentMode = 0;
        bool running = true;

        while (running && window.isOpen())
        {
            GLfloat deltaTime = clock.restart().asSeconds();
            elapsedTime += deltaTime;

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
                        0, 0,
                        static_cast<GLsizei>(resized->size.x),
                        static_cast<GLsizei>(resized->size.y)
                    ));
                }

                if (const auto* mouseButton = event->getIf<sf::Event::MouseButtonPressed>())
                {
                    if (mouseButton->button == sf::Mouse::Button::Left)
                    {
                        currentMode = (currentMode + 1) % 2;
                        continue;
                    }
                }

                if (const auto* keyReleased = event->getIf<sf::Event::KeyReleased>())
                {
                    if (keyReleased->code == sf::Keyboard::Key::L)
                    {
                        try
                        {
                            ReloadModel(
                                window, vao, vbo, texture,
                                vertexCount, coordAttrib, texCoordAttrib
                            );
                        }
                        catch (const exception& error)
                        {
                            cerr << error.what() << endl;
                            MessageBoxA(
                                window.getNativeHandle(), error.what(),
                                "Model loading error", MB_OK | MB_ICONERROR
                            );
                        }

                        clock.restart();
                        continue;
                    }
                }

                HandleTask4Event(*event);
            }

            if (!running)
                break;

            if (currentMode == 1)
                UpdateTask3(elapsedTime, orbitMatrices, MODEL_COUNT);

            const GLfloat (*activeMatrices)[16] = currentMode == 0 ? staticMatrices : orbitMatrices;
            UpdateTask4(window, deltaTime, view, projection);

            GL_CALL(glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT));

            Draw(
                program, vao, texture, vertexCount,
                modelUniform, viewUniform, projectionUniform, textureUniform,
                activeMatrices, view, projection
            );

            window.display();
        }

        Release(program, vao, vbo, texture);

        window.close();
    }
    catch (const exception& error)
    {
        cerr << error.what() << endl;
        return 1;
    }

    return 0;
}
