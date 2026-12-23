#include <GL/glew.h>
#include <SFML/Graphics/Image.hpp>
#include <SFML/System/Clock.hpp>
#include <SFML/Window.hpp>
#include <algorithm>
#include <cmath>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

using sf::Keyboard::Key;
using sf::Keyboard::isKeyPressed;

struct Vertex
{
    sf::Vector3f coord;
    sf::Vector3f normal;
    sf::Vector2f uv;
};

struct Model
{
    int first;
    int count;
};

struct Object
{
    const char* name;
    sf::Vector3f position;
    float scale;
};

const int lampCount = 4;

static std::vector<Object> objects;
static std::vector<sf::Vector3f> parcels;
static sf::Image heightMap;

static sf::Vector3f ship(-10, 10, 18);
static sf::Vector3f front(0, 0, -1);
static float angle = 0;
static bool aim = false;

static std::map<std::string, Model> models;

static GLuint program;
static GLuint vao;
static GLuint vbo;
static GLuint textures[3];

static GLint positionLocation;
static GLint scaleLocation;
static GLint angleLocation;

void CheckOpenGLError(const char* operation)
{
    GLenum error = glGetError();

    if (error != GL_NO_ERROR) throw std::runtime_error(std::string(operation) + ": OpenGL error " + std::to_string(error));
}

#define GL_CALL(call) do { call; CheckOpenGLError(#call); } while (false)

void LoadOBJ(const std::filesystem::path& path, std::vector<Vertex>& vertices)
{
    std::ifstream file(path);

    if (!file) throw std::runtime_error("Не удалось открыть model.obj");

    std::vector<sf::Vector3f> points;
    std::vector<sf::Vector3f> normals;
    std::vector<sf::Vector2f> coords;

    std::string line;
    std::string type;
    std::string name;

    while (std::getline(file, line))
    {
        std::istringstream in(line);

        if (!(in >> type)) continue;

        if (type == "o")
        {
            in >> name;
            models[name] = {int(vertices.size()), 0};
        }
        else if (type == "v" || type == "vn")
        {
            sf::Vector3f point;
            in >> point.x >> point.y >> point.z;

            if (type == "v") points.push_back(point);
            else normals.push_back(point);
        }
        else if (type == "vt")
        {
            sf::Vector2f uv;
            in >> uv.x >> uv.y;

            coords.push_back({uv.x, 1 - uv.y});
        }
        else if (type == "f")
        {
            for (int i = 0; i < 3; i++)
            {
                int v;
                int t;
                int n;
                char slash;

                if (!(in >> v >> slash >> t >> slash >> n)) throw std::runtime_error("Ошибка в model.obj");

                vertices.push_back({points.at(v - 1), normals.at(n - 1), coords.at(t - 1)});
            }

            models[name].count += 3;
        }
    }
}

void AddShader(GLenum type, const std::filesystem::path& path)
{
    std::ifstream file(path);

    if (!file) throw std::runtime_error("Не найден файл шейдера");

    std::string text((std::istreambuf_iterator<char>(file)), {});
    const char* source = text.c_str();

    GLuint shader;

    GL_CALL(shader = glCreateShader(type));
    GL_CALL(glShaderSource(shader, 1, &source, nullptr));
    GL_CALL(glCompileShader(shader));

    GLint compiled;
    GL_CALL(glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled));

    if (!compiled)
    {
        char log[1024];
        GL_CALL(glGetShaderInfoLog(shader, sizeof(log), nullptr, log));
        throw std::runtime_error(log);
    }

    GL_CALL(glAttachShader(program, shader));
    GL_CALL(glDeleteShader(shader));
}

GLint GetUniform(const char* name)
{
    GLint location;
    GL_CALL(location = glGetUniformLocation(program, name));

    if (location == -1) throw std::runtime_error(std::string("Не найден ") + name);

    return location;
}

void SetAttribute(const char* name, int count, size_t offset)
{
    GLint index;
    GL_CALL(index = glGetAttribLocation(program, name));

    GL_CALL(glEnableVertexAttribArray(index));
    GL_CALL(glVertexAttribPointer(index, count, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<const void*>(offset)));
}

void Init(const std::filesystem::path& assets, std::vector<Vertex>& vertices, const sf::Vector3f* lights)
{
    GL_CALL(program = glCreateProgram());

    AddShader(GL_VERTEX_SHADER, assets / "vertex.glsl");
    AddShader(GL_FRAGMENT_SHADER, assets / "fragment.glsl");
    GL_CALL(glLinkProgram(program));

    GLint linked;
    GL_CALL(glGetProgramiv(program, GL_LINK_STATUS, &linked));

    if (!linked)
    {
        char log[1024];
        GL_CALL(glGetProgramInfoLog(program, sizeof(log), nullptr, log));
        throw std::runtime_error(log);
    }

    GL_CALL(glUseProgram(program));

    positionLocation = GetUniform("position");
    scaleLocation = GetUniform("scale");
    angleLocation = GetUniform("angle");

    GL_CALL(glUniform3fv(GetUniform("lights[0]"), lampCount, &lights[0].x));

    models["field"] = {0, int(vertices.size())};
    LoadOBJ(assets / "model.obj", vertices);

    GL_CALL(glGenVertexArrays(1, &vao));
    GL_CALL(glBindVertexArray(vao));

    GL_CALL(glGenBuffers(1, &vbo));
    GL_CALL(glBindBuffer(GL_ARRAY_BUFFER, vbo));
    GL_CALL(glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), vertices.data(), GL_STATIC_DRAW));

    SetAttribute("coord", 3, offsetof(Vertex, coord));
    SetAttribute("normal", 3, offsetof(Vertex, normal));
    SetAttribute("texCoord", 2, offsetof(Vertex, uv));

    const char* files[] = {"texture.png", "normal.png", "snow.png"};
    const char* samplers[] = {"textureAtlas", "normalMap", "snow"};

    GL_CALL(glGenTextures(3, textures));

    for (int i = 0; i < 3; i++)
    {
        sf::Image image(assets / files[i]);
        sf::Vector2u size = image.getSize();

        GL_CALL(glActiveTexture(GL_TEXTURE0 + i));
        GL_CALL(glBindTexture(GL_TEXTURE_2D, textures[i]));
        GL_CALL(glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR));
        GL_CALL(glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, size.x, size.y, 0, GL_RGBA, GL_UNSIGNED_BYTE, image.getPixelsPtr()));
        GL_CALL(glGenerateMipmap(GL_TEXTURE_2D));

        GL_CALL(glUniform1i(GetUniform(samplers[i]), i));
    }

    GL_CALL(glClearColor(0.58f, 0.76f, 0.94f, 1));
    GL_CALL(glEnable(GL_DEPTH_TEST));
}

void DrawModel(const char* name, sf::Vector3f position, float scale = 1, float angle = 0)
{
    const Model& model = models.at(name);

    GL_CALL(glUniform3f(positionLocation, position.x, position.y, position.z));
    GL_CALL(glUniform1f(scaleLocation, scale));
    GL_CALL(glUniform1f(angleLocation, angle));

    GL_CALL(glDrawArrays(GL_TRIANGLES, model.first, model.count));
}

void BeginDraw(sf::Vector2u size, sf::Vector3f position, sf::Vector3f front, sf::Vector3f up, bool aim)
{
    GL_CALL(glViewport(0, 0, size.x, size.y));
    GL_CALL(glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT));

    front = front.normalized();

    sf::Vector3f right = front.cross(up).normalized();

    up = right.cross(front);

    GLfloat viewMatrix[16] =
    {
        right.x, up.x, -front.x, 0,
        right.y, up.y, -front.y, 0,
        right.z, up.z, -front.z, 0,
        -right.dot(position), -up.dot(position), front.dot(position), 1
    };

    float aspect = float(size.x) / size.y;
    float f = 1.0f / std::tan(65.0f * 3.14159265f / 360.0f);

    float zNear = 0.1f;
    float zFar = 180.0f;

    GLfloat projectionMatrix[16] =
    {
        f / aspect, 0, 0, 0,
        0, f, 0, 0,
        0, 0, (zFar + zNear) / (zNear - zFar), -1,
        0, 0, 2 * zFar * zNear / (zNear - zFar), 0
    };

    GL_CALL(glUniformMatrix4fv(GetUniform("view"), 1, GL_FALSE, viewMatrix));
    GL_CALL(glUniformMatrix4fv(GetUniform("projection"), 1, GL_FALSE, projectionMatrix));

    sf::Vector2f sight(0, 0);

    if (aim) sight = sf::Vector2f(size.x / 2.0f, size.y / 2.0f);

    GL_CALL(glUniform2f(GetUniform("sight"), sight.x, sight.y));

    GL_CALL(glUniform1i(GetUniform("field"), 1));
    DrawModel("field", {0, 0, 0});
    GL_CALL(glUniform1i(GetUniform("field"), 0));
}

void Release()
{
    GL_CALL(glDeleteTextures(3, textures));
    GL_CALL(glDeleteVertexArrays(1, &vao));
    GL_CALL(glDeleteBuffers(1, &vbo));
    GL_CALL(glUseProgram(0));
    GL_CALL(glDeleteProgram(program));
}

float Height(int x, int z)
{
    if (x < -64) x = -64;
    if (x > 64) x = 64;
    if (z < -64) z = -64;
    if (z > 64) z = 64;

    sf::Color pixel = heightMap.getPixel({unsigned(x + 64), unsigned(z + 64)});

    return pixel.r * 5.0f / 255.0f - 1.5f;
}

void BuildField(std::vector<Vertex>& vertices)
{
    std::vector<Vertex> grid;

    for (int z = -64; z <= 64; z++)
    {
        for (int x = -64; x <= 64; x++)
        {
            sf::Vector3f position(float(x), Height(x, z), float(z));

            float dx = Height(x - 1, z) - Height(x + 1, z);
            float dz = Height(x, z - 1) - Height(x, z + 1);

            sf::Vector3f normal(dx, 2, dz);
            sf::Vector2f uv(x / 10.0f, z / 10.0f);

            grid.push_back({position, normal.normalized(), uv});
        }
    }

    vertices.reserve(128 * 128 * 6);

    for (int z = 0; z < 128; z++)
    {
        for (int x = 0; x < 128; x++)
        {
            int i = z * 129 + x;

            vertices.push_back(grid[i]);
            vertices.push_back(grid[i + 129]);
            vertices.push_back(grid[i + 1]);

            vertices.push_back(grid[i + 1]);
            vertices.push_back(grid[i + 129]);
            vertices.push_back(grid[i + 130]);
        }
    }
}

void InitScene(const std::filesystem::path& assets)
{
    if (!heightMap.loadFromFile(assets / "height.png") || heightMap.getSize() != sf::Vector2u(129, 129))
        throw std::runtime_error("Нужна карта высот 129x129");

    std::vector<sf::Vector3f> places;
    sf::Vector3f lights[lampCount];
    int index = 0;

    for (int x = -21; x <= 21; x += 7)
    {
        for (int z = -21; z <= 21; z += 7)
        {
            sf::Vector3f position(float(x), Height(x, z), float(z));

            if (x == 0 && z == 0) objects.push_back({"tree", position, 1});
            else if (std::abs(x) == 7 && std::abs(z) == 7)
            {
                objects.push_back({"lamp", position, 1});

                lights[index] = position + sf::Vector3f(0, 3.55f, 0);
                index++;
            }
            else places.push_back(position);
        }
    }

    std::mt19937 random(unsigned(std::time(nullptr)));
    std::shuffle(places.begin(), places.end(), random);

    for (int i = 0; i < 8; i++)
    {
        objects.push_back({"house", places[i], 1});
        objects.push_back({"pine", places[i + 8], 0.6f});
        objects.push_back({"snowman", places[i + 16], 1});
    }

    std::vector<Vertex> field;
    BuildField(field);
    Init(assets, field, lights);
}

void Move(float deltaTime)
{
    float turn = 1.5f * deltaTime;

    if (isKeyPressed(Key::Left)) angle -= turn;
    if (isKeyPressed(Key::Right)) angle += turn;

    float x = sin(angle);
    float z = -cos(angle);

    front = sf::Vector3f(x, 0, z);

    sf::Vector3f right = front.cross({0, 1, 0});

    float step = 7.0f * deltaTime;

    if (isKeyPressed(Key::W)) ship += front * step;
    if (isKeyPressed(Key::S)) ship -= front * step;
    if (isKeyPressed(Key::A)) ship -= right * step;
    if (isKeyPressed(Key::D)) ship += right * step;
    if (isKeyPressed(Key::Q)) ship.y -= step;
    if (isKeyPressed(Key::E)) ship.y += step;

    if (ship.x < -26) ship.x = -26;
    if (ship.x > 26) ship.x = 26;
    if (ship.y < 6) ship.y = 6;
    if (ship.y > 17) ship.y = 17;
    if (ship.z < -26) ship.z = -26;
    if (ship.z > 26) ship.z = 26;
}

void HandleEvent(const sf::Event& event)
{
    const auto* key = event.getIf<sf::Event::KeyPressed>();

    if (!key) return;

    if (key->code == Key::C) aim = !aim;
    if (key->code == Key::Space) parcels.push_back(ship - sf::Vector3f(0, 3, 0));
}

float GroundHeight(sf::Vector3f position)
{
    int x = int(std::floor(position.x));
    int z = int(std::floor(position.z));

    float dx = position.x - x;
    float dz = position.z - z;

    float h1 = Height(x, z);
    float h2 = Height(x + 1, z);
    float h3 = Height(x, z + 1);
    float h4 = Height(x + 1, z + 1);

    if (dx + dz <= 1) return h1 * (1 - dx - dz) + h2 * dx + h3 * dz;

    return h4 * (dx + dz - 1) + h3 * (1 - dx) + h2 * (1 - dz);
}

void UpdateParcels(float deltaTime)
{
    float step = 6.0f * deltaTime;

    for (int i = int(parcels.size()) - 1; i >= 0; i--)
    {
        sf::Vector3f& parcel = parcels[i];
        parcel.y -= step;

        if (parcel.y - 0.28f <= GroundHeight(parcel)) parcels.erase(parcels.begin() + i);
    }
}

void Draw(sf::Vector2u size)
{
    if (size.x == 0 || size.y == 0) return;

    if (aim)
    {
        sf::Vector3f position = ship;
        position.y -= 2.5f;

        BeginDraw(size, position, {0, -1, 0}, front, true);
    }
    else
    {
        sf::Vector3f position = ship - front * 12.0f;
        position.y += 8.0f;

        sf::Vector3f target = ship;
        target.y -= 2.0f;

        BeginDraw(size, position, target - position, {0, 1, 0}, false);
        DrawModel("ship", ship, 1, angle);
    }

    for (const Object& obj : objects) DrawModel(obj.name, obj.position, obj.scale);

    for (sf::Vector3f parcel : parcels) DrawModel("parcel", parcel);
}

int main(int argc, char* argv[])
{
    sf::ContextSettings settings;
    settings.majorVersion = 3;
    settings.minorVersion = 3;
    settings.attributeFlags = sf::ContextSettings::Core;
    settings.depthBits = 24;
    settings.antiAliasingLevel = 4;

    sf::Window window(sf::VideoMode({1280, 720}), "Airship", sf::State::Windowed, settings);
    window.setVerticalSyncEnabled(true);
    window.setKeyRepeatEnabled(false);

    try
    {
        if (glewInit() != GLEW_OK || !GLEW_VERSION_3_3) throw std::runtime_error("Ошибка GLEW");

        InitScene(std::filesystem::path(argv[0]).parent_path() / "assets");

        sf::Clock clock;
        bool running = true;

        while (running)
        {
            float deltaTime = clock.restart().asSeconds();

            if (deltaTime > 0.05f) deltaTime = 0.05f;

            while (const auto event = window.pollEvent())
            {
                if (event->is<sf::Event::Closed>()) running = false;

                HandleEvent(*event);
            }

            if (window.hasFocus()) Move(deltaTime);

            UpdateParcels(deltaTime);
            Draw(window.getSize());
            window.display();
        }

        Release();
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
