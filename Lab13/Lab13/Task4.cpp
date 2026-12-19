#include <GL/glew.h>
#include <SFML/Window.hpp>
#include <algorithm>
#include <cmath>

using namespace std;

void HandleTask4Event(const sf::Event&)
{
}

void UpdateTask4(sf::Window& window, GLfloat, GLfloat* view, GLfloat* projection)
{
    constexpr GLfloat PI = 3.14159265358979323846f;
    constexpr GLfloat NEAR_PLANE = 0.1f;
    constexpr GLfloat FAR_PLANE = 100.0f;

    GLfloat angle = 30.0f * PI / 180.0f;
    GLfloat c = cos(angle);
    GLfloat s = sin(angle);

    GLfloat fixedView[16] = {
        1.0f, 0.0f, 0.0f, 0.0f,
        0.0f, c, s, 0.0f,
        0.0f, -s, c, 0.0f,
        0.0f, 0.0f, -8.0f, 1.0f
    };

    copy(fixedView, fixedView + 16, view);

    sf::Vector2u size = window.getSize();

    GLfloat aspect = size.x != 0 && size.y != 0? static_cast<GLfloat>(size.x) / static_cast<GLfloat>(size.y) : 1.0f;

    GLfloat f = 1.0f / tan(45.0f * PI / 360.0f);

    GLfloat fixedProjection[16] = {
        f / aspect, 0.0f, 0.0f, 0.0f,
        0.0f, f, 0.0f, 0.0f,
        0.0f, 0.0f, (FAR_PLANE + NEAR_PLANE) / (NEAR_PLANE - FAR_PLANE), -1.0f,
        0.0f, 0.0f, 2.0f * FAR_PLANE * NEAR_PLANE / (NEAR_PLANE - FAR_PLANE), 0.0f
    };

    copy(fixedProjection, fixedProjection + 16, projection);
}
