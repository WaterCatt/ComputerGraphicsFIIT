#include <GL/glew.h>
#include <SFML/Window.hpp>
#include <SFML/System/Clock.hpp>
#include <windows.h>
#include <cmath>

using sf::Keyboard::Key;
using sf::Keyboard::isKeyPressed;

struct Light
{
    sf::Vector3f position;
    float intensity;
    float angleX = 0;
    float angleY = 0;
};

static Light point = {{1.8f, 1.5f, 0.3f}, 1.6f};
static Light sun = {{}, 0.65f, -0.9f, 0.6f};
static Light spot = {{0, 3.5f, 3}, 3.0f, -0.75f};
static float spotAngle = 18.0f;
static Light* current = &point;

const char* LightShaderSource()
{
    return R"(
struct LightSample
{
    vec3 direction; // от фрагмента к источнику
    vec3 radiance;
};

uniform vec3 pointPosition;
uniform float pointIntensity;

uniform vec3 sunDirection;
uniform float sunIntensity;

uniform vec3 spotPosition;
uniform vec3 spotDirection;
uniform float spotIntensity;
uniform float spotCosCutoff;

LightSample localLight(vec3 position, vec3 worldPosition, vec3 intensity)
{
    vec3 direction = position - worldPosition;
    float d = length(direction);

    if (d < 0.0001) return LightSample(vec3(0, 1, 0), vec3(0));

    float attenuation = 1.0 / (1.0 + 0.14 * d + 0.07 * d * d);

    return LightSample(direction / d, intensity * attenuation);
}

LightSample pointLight(vec3 worldPosition)
{
    vec3 color = vec3(1.0, 0.65, 0.3);
    return localLight(pointPosition, worldPosition, color * pointIntensity);
}

LightSample directionalLight(vec3 worldPosition)
{
    vec3 color = vec3(0.8, 0.9, 1.0);
    return LightSample(-sunDirection, color * sunIntensity);
}

LightSample spotLight(vec3 worldPosition)
{
    LightSample light = localLight(spotPosition, worldPosition, vec3(spotIntensity));

    float spotEffect = dot(spotDirection, -light.direction);

    if (spotEffect < spotCosCutoff) light.radiance = vec3(0);
    else light.radiance *= pow(spotEffect, 12.0);

    return light;
}
)";
}

static sf::Vector3f Direction(const Light& light)
{
    float x = sin(light.angleY) * cos(light.angleX);
    float y = sin(light.angleX);
    float z = -cos(light.angleY) * cos(light.angleX);

    return sf::Vector3f(x, y, z);
}

static void UpdateLights(float deltaTime)
{
    if (isKeyPressed(Key::Num1)) current = &point;
    if (isKeyPressed(Key::Num2)) current = &sun;
    if (isKeyPressed(Key::Num3)) current = &spot;

    if (isKeyPressed(Key::Hyphen)) current->intensity -= deltaTime;
    if (isKeyPressed(Key::Equal)) current->intensity += deltaTime;

    if (current->intensity < 0) current->intensity = 0;

    if (current != &sun)
    {
        float step = 2.0f * deltaTime;

        if (isKeyPressed(Key::I)) current->position.z -= step;
        if (isKeyPressed(Key::K)) current->position.z += step;
        if (isKeyPressed(Key::J)) current->position.x -= step;
        if (isKeyPressed(Key::L)) current->position.x += step;
        if (isKeyPressed(Key::U)) current->position.y -= step;
        if (isKeyPressed(Key::O)) current->position.y += step;
    }

    if (current != &point)
    {
        float turn = 1.5f * deltaTime;

        if (isKeyPressed(Key::F)) current->angleY -= turn;
        if (isKeyPressed(Key::H)) current->angleY += turn;
        if (isKeyPressed(Key::T)) current->angleX += turn;
        if (isKeyPressed(Key::G)) current->angleX -= turn;

        if (current->angleX > 1.57f) current->angleX = 1.57f;
        if (current->angleX < -1.57f) current->angleX = -1.57f;
    }

    if (current == &spot)
    {
        if (isKeyPressed(Key::LBracket)) spotAngle -= 30.0f * deltaTime;
        if (isKeyPressed(Key::RBracket)) spotAngle += 30.0f * deltaTime;

        if (spotAngle < 1) spotAngle = 1;
        if (spotAngle > 89) spotAngle = 89;
    }
}

static void SetVector(GLuint program, const char* name, sf::Vector3f v)
{
    glUniform3f(glGetUniformLocation(program, name), v.x, v.y, v.z);
}

void SetLightUniforms(GLuint program)
{
    static sf::Clock clock;
    float deltaTime = clock.restart().asSeconds();

    if (deltaTime > 0.1f) deltaTime = 0.1f;
    if (GetActiveWindow()) UpdateLights(deltaTime);

    SetVector(program, "pointPosition", point.position);
    glUniform1f(glGetUniformLocation(program, "pointIntensity"), point.intensity);

    SetVector(program, "sunDirection", Direction(sun));
    glUniform1f(glGetUniformLocation(program, "sunIntensity"), sun.intensity);

    float cutoff = cos(spotAngle * 3.14159265f / 180.0f);

    SetVector(program, "spotPosition", spot.position);
    SetVector(program, "spotDirection", Direction(spot));
    glUniform1f(glGetUniformLocation(program, "spotIntensity"), spot.intensity);
    glUniform1f(glGetUniformLocation(program, "spotCosCutoff"), cutoff);
}
