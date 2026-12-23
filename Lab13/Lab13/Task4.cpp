#include <GL/glew.h>
#include <SFML/Window.hpp>
#include <algorithm>
#include <cmath>

using sf::Keyboard::Key;
using sf::Keyboard::isKeyPressed;

static const sf::Vector3f start(0, 4, 8);
static const float startAngle = -0.5f;

static sf::Vector3f position = start;
static float angleX = startAngle;
static float angleY = 0;

void HandleTask4Event(const sf::Event& event)
{
    const auto* key = event.getIf<sf::Event::KeyPressed>();

    if (key && key->code == Key::R)
    {
        position = start;
        angleX = startAngle;
        angleY = 0;
    }
}

void UpdateTask4(sf::Window& window, GLfloat deltaTime, GLfloat* view, GLfloat* projection)
{
    sf::Vector2u size = window.getSize();

    if (size.x == 0 || size.y == 0) return;

    if (!window.hasFocus()) deltaTime = 0;

    float turn = 1.5f * deltaTime;

    if (isKeyPressed(Key::Left)) angleY -= turn;
    if (isKeyPressed(Key::Right)) angleY += turn;
    if (isKeyPressed(Key::Up)) angleX += turn;
    if (isKeyPressed(Key::Down)) angleX -= turn;

    if (angleX > 1.55f) angleX = 1.55f;
    if (angleX < -1.55f) angleX = -1.55f;

    float x = sin(angleY) * cos(angleX);
    float y = sin(angleX);
    float z = -cos(angleY) * cos(angleX);

    sf::Vector3f front(x, y, z);

    sf::Vector3f right = front.cross({0, 1, 0}).normalized();

    sf::Vector3f up = right.cross(front);

    float step = 3.0f * deltaTime;

    if (isKeyPressed(Key::W)) position += front * step;
    if (isKeyPressed(Key::S)) position -= front * step;
    if (isKeyPressed(Key::A)) position -= right * step;
    if (isKeyPressed(Key::D)) position += right * step;
    if (isKeyPressed(Key::Q)) position.y -= step;
    if (isKeyPressed(Key::E)) position.y += step;

    GLfloat viewMatrix[16] = 
    {
        right.x, up.x, -front.x, 0,
        right.y, up.y, -front.y, 0,
        right.z, up.z, -front.z, 0,
        -right.dot(position), -up.dot(position), front.dot(position), 1
    };

    std::copy(viewMatrix, viewMatrix + 16, view);

    float aspect = float(size.x) / size.y;
    float f = 1.0f / std::tan(45.0f * 3.14159265f / 360.0f);

    float zNear = 0.1f;
    float zFar = 100.0f;

    GLfloat projectionMatrix[16] = 
    {
        f / aspect, 0, 0, 0,
        0, f, 0, 0,
        0, 0, (zFar + zNear) / (zNear - zFar), -1,
        0, 0, 2 * zFar * zNear / (zNear - zFar), 0
    };

    std::copy(projectionMatrix, projectionMatrix + 16, projection);
}
