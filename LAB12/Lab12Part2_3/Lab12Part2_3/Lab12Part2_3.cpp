#include <GL/glew.h>
#include <SFML/Graphics/Image.hpp>
#include <SFML/Window.hpp>
#include <algorithm>
#include <cstddef>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>

static GLuint program, vao, vbo, textures[2];
static GLint angleXLocation, angleYLocation, modeLocation, blendLocation;
static float angleX = 0.4f, angleY = 0.6f;
static int mode = 1;
static int blendStep = 5;

struct Vertex
{
	GLfloat x, y, z, r, g, b, u, v;
};

void CheckOpenGLError(const char* operation)
{
	GLenum error = glGetError();
	if (error != GL_NO_ERROR)
		throw std::runtime_error(std::string(operation) + ": OpenGL error " + std::to_string(error));
}

#define GL_CALL(call) do { call; CheckOpenGLError(#call); } while (false)

void AddShader(GLenum type, const char* source)
{
	GLuint shader;
	GL_CALL(shader = glCreateShader(type));
	GL_CALL(glShaderSource(shader, 1, &source, nullptr));
	GL_CALL(glCompileShader(shader));

	GLint compiled = 0;
	GL_CALL(glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled));
	if (compiled == 0)
	{
		char log[1024] = {};
		GL_CALL(glGetShaderInfoLog(shader, sizeof(log), nullptr, log));
		GL_CALL(glDeleteShader(shader));
		throw std::runtime_error(std::string("Ошибка компиляции шейдера:\n") + log);
	}

	GL_CALL(glAttachShader(program, shader));
	GL_CALL(glDeleteShader(shader));
}

void InitVBO()
{
	const Vertex v[] = {
		{ -0.5f, -0.5f,  0.5f,  0, 0, 1,  0, 0 },
		{  0.5f, -0.5f,  0.5f,  1, 0, 1,  1, 0 },
		{  0.5f,  0.5f,  0.5f,  1, 1, 1,  1, 1 },
		{ -0.5f, -0.5f,  0.5f,  0, 0, 1,  0, 0 },
		{  0.5f,  0.5f,  0.5f,  1, 1, 1,  1, 1 },
		{ -0.5f,  0.5f,  0.5f,  0, 1, 1,  0, 1 },

		{  0.5f, -0.5f, -0.5f,  1, 0, 0,  0, 0 },
		{ -0.5f, -0.5f, -0.5f,  0, 0, 0,  1, 0 },
		{ -0.5f,  0.5f, -0.5f,  0, 1, 0,  1, 1 },
		{  0.5f, -0.5f, -0.5f,  1, 0, 0,  0, 0 },
		{ -0.5f,  0.5f, -0.5f,  0, 1, 0,  1, 1 },
		{  0.5f,  0.5f, -0.5f,  1, 1, 0,  0, 1 },

		{ -0.5f, -0.5f, -0.5f,  0, 0, 0,  0, 0 },
		{ -0.5f, -0.5f,  0.5f,  0, 0, 1,  1, 0 },
		{ -0.5f,  0.5f,  0.5f,  0, 1, 1,  1, 1 },
		{ -0.5f, -0.5f, -0.5f,  0, 0, 0,  0, 0 },
		{ -0.5f,  0.5f,  0.5f,  0, 1, 1,  1, 1 },
		{ -0.5f,  0.5f, -0.5f,  0, 1, 0,  0, 1 },

		{  0.5f, -0.5f,  0.5f,  1, 0, 1,  0, 0 },
		{  0.5f, -0.5f, -0.5f,  1, 0, 0,  1, 0 },
		{  0.5f,  0.5f, -0.5f,  1, 1, 0,  1, 1 },
		{  0.5f, -0.5f,  0.5f,  1, 0, 1,  0, 0 },
		{  0.5f,  0.5f, -0.5f,  1, 1, 0,  1, 1 },
		{  0.5f,  0.5f,  0.5f,  1, 1, 1,  0, 1 },

		{ -0.5f,  0.5f,  0.5f,  0, 1, 1,  0, 0 },
		{  0.5f,  0.5f,  0.5f,  1, 1, 1,  1, 0 },
		{  0.5f,  0.5f, -0.5f,  1, 1, 0,  1, 1 },
		{ -0.5f,  0.5f,  0.5f,  0, 1, 1,  0, 0 },
		{  0.5f,  0.5f, -0.5f,  1, 1, 0,  1, 1 },
		{ -0.5f,  0.5f, -0.5f,  0, 1, 0,  0, 1 },

		{ -0.5f, -0.5f, -0.5f,  0, 0, 0,  0, 0 },
		{  0.5f, -0.5f, -0.5f,  1, 0, 0,  1, 0 },
		{  0.5f, -0.5f,  0.5f,  1, 0, 1,  1, 1 },
		{ -0.5f, -0.5f, -0.5f,  0, 0, 0,  0, 0 },
		{  0.5f, -0.5f,  0.5f,  1, 0, 1,  1, 1 },
		{ -0.5f, -0.5f,  0.5f,  0, 0, 1,  0, 1 },
	};

	GLint coord, vertexColor, texCoord;
	GL_CALL(coord = glGetAttribLocation(program, "coord"));
	GL_CALL(vertexColor = glGetAttribLocation(program, "vertexColor"));
	GL_CALL(texCoord = glGetAttribLocation(program, "texCoord"));

	if (coord == -1) throw std::runtime_error("coord not found");
	if (vertexColor == -1) throw std::runtime_error("vertexColor not found");
	if (texCoord == -1) throw std::runtime_error("texCoord not found");

	GL_CALL(glGenVertexArrays(1, &vao));
	GL_CALL(glBindVertexArray(vao));

	GL_CALL(glGenBuffers(1, &vbo));
	GL_CALL(glBindBuffer(GL_ARRAY_BUFFER, vbo));
	GL_CALL(glBufferData(GL_ARRAY_BUFFER, sizeof(v), v, GL_STATIC_DRAW));

	GL_CALL(glEnableVertexAttribArray(coord));
	GL_CALL(glVertexAttribPointer(coord, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), nullptr));

	GL_CALL(glEnableVertexAttribArray(vertexColor));
	GL_CALL(glVertexAttribPointer(vertexColor, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<const void*>(offsetof(Vertex, r))));

	GL_CALL(glEnableVertexAttribArray(texCoord));
	GL_CALL(glVertexAttribPointer(texCoord, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<const void*>(offsetof(Vertex, u))));

	GL_CALL(glBindBuffer(GL_ARRAY_BUFFER, 0));
	GL_CALL(glBindVertexArray(0));
}

GLint GetUniform(const char* name)
{
	GLint location;
	GL_CALL(location = glGetUniformLocation(program, name));
	if (location == -1) throw std::runtime_error(std::string("Не найден ") + name);
	return location;
}

void InitTextures(const std::filesystem::path& textureDir)
{
	const char* files[] = { "d.jpg", "c.jpg" };
	GL_CALL(glGenTextures(2, textures));

	for (int i = 0; i < 2; i++)
	{
		sf::Image image;

		if (!image.loadFromFile(textureDir / files[i]))
		{
			throw std::runtime_error(std::string("Это конец ") + files[i]);
		}

		image.flipVertically();
		const auto size = image.getSize();

		GL_CALL(glActiveTexture(GL_TEXTURE0 + i));
		GL_CALL(glBindTexture(GL_TEXTURE_2D, textures[i]));
		GL_CALL(glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR));
		GL_CALL(glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, size.x, size.y, 0, GL_RGBA, GL_UNSIGNED_BYTE, image.getPixelsPtr()));
	}
}

void Init(const std::filesystem::path& textureDir)
{
	const char* vertexSource = R"(
#version 330 core
in vec3 coord;
in vec3 vertexColor;
in vec2 texCoord;
uniform float angleY;
uniform float angleX;
out vec3 interpolatedColor;
out vec2 uv;

void main()
{
	float x = coord.x*cos(angleY)+coord.z*sin(angleY);
	float z = -coord.x*sin(angleY)+coord.z*cos(angleY);

	float y = coord.y*cos(angleX)-z*sin(angleX);
	z = coord.y*sin(angleX)+z*cos(angleX);

	gl_Position = vec4(x, y, -z, 1.0);
	interpolatedColor = vertexColor;
	uv = texCoord;
}
)";

	const char* fragmentSource = R"(
#version 330 core
in vec3 interpolatedColor;
in vec2 uv;
uniform sampler2D firstTexture;
uniform sampler2D secondTexture;
uniform int mode;
uniform float blend;
out vec4 color;

void main()
{
	vec4 first = texture(firstTexture, uv);
	vec4 second = texture(secondTexture, uv);

	if (mode == 1)
		color = mix(first, vec4(interpolatedColor, 1.0), blend);
	else
		color = mix(first, second, blend);
}
)";

	GL_CALL(program = glCreateProgram());
	AddShader(GL_VERTEX_SHADER, vertexSource);
	AddShader(GL_FRAGMENT_SHADER, fragmentSource);
	GL_CALL(glLinkProgram(program));

	GLint linked = 0;
	GL_CALL(glGetProgramiv(program, GL_LINK_STATUS, &linked));
	if (linked == 0)
	{
		char log[1024] = {};
		GL_CALL(glGetProgramInfoLog(program, sizeof(log), nullptr, log));
		throw std::runtime_error(std::string("Ошибка сборки шейдерной программы:\n") + log);
	}

	angleXLocation = GetUniform("angleX");
	angleYLocation = GetUniform("angleY");
	modeLocation = GetUniform("mode");
	blendLocation = GetUniform("blend");

	GL_CALL(glUseProgram(program));
	GL_CALL(glUniform1i(GetUniform("firstTexture"), 0));
	GL_CALL(glUniform1i(GetUniform("secondTexture"), 1));
	GL_CALL(glUseProgram(0));

	InitVBO();
	InitTextures(textureDir);
	GL_CALL(glEnable(GL_DEPTH_TEST));
}

void Draw(sf::Vector2u size)
{
	int side = std::min(size.x, size.y);
	GL_CALL(glViewport((size.x - side) / 2, (size.y - side) / 2, side, side));
	GL_CALL(glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT));
	GL_CALL(glUseProgram(program));

	GL_CALL(glUniform1f(angleXLocation, angleX));
	GL_CALL(glUniform1f(angleYLocation, angleY));
	GL_CALL(glUniform1i(modeLocation, mode));
	GL_CALL(glUniform1f(blendLocation, blendStep / 10.0f));

	GL_CALL(glBindVertexArray(vao));
	GL_CALL(glDrawArrays(GL_TRIANGLES, 0, 36));
	GL_CALL(glBindVertexArray(0));
	GL_CALL(glUseProgram(0));
}

void Release()
{
	GL_CALL(glDeleteTextures(2, textures));
	GL_CALL(glDeleteVertexArrays(1, &vao));
	GL_CALL(glDeleteBuffers(1, &vbo));
	GL_CALL(glDeleteProgram(program));
}

void KeyPressed(sf::Keyboard::Key key)
{
	using Key = sf::Keyboard::Key;
	if (key == Key::A) angleY -= 0.05f;
	if (key == Key::D) angleY += 0.05f;
	if (key == Key::W) angleX -= 0.05f;
	if (key == Key::S) angleX += 0.05f;

	if (key == Key::Num1) mode = 1;
	if (key == Key::Num2) mode = 2;
	if (key == Key::Left && blendStep > 0) blendStep--;
	if (key == Key::Right && blendStep < 10) blendStep++;
}

int main(int argc, char* argv[])
{
	sf::ContextSettings settings;
	settings.majorVersion = 3;
	settings.minorVersion = 3;
	settings.attributeFlags = sf::ContextSettings::Core;
	settings.depthBits = 24;

	sf::Window window(sf::VideoMode({1280, 720}), "lab 12 2_3", sf::State::Windowed, settings);

	if (glewInit() != GLEW_OK || !GLEW_VERSION_3_3)
	{
		std::cerr << "Ошибка Glew\n";
		return 1;
	}

	try
	{
		const auto textureDir = std::filesystem::path(argv[0]).parent_path() / "textures";
		Init(textureDir);

		bool running = true;
		while (running)
		{
			while (const auto event = window.pollEvent())
			{
				if (event->is<sf::Event::Closed>()) running = false;

				if (const auto* key = event->getIf<sf::Event::KeyPressed>())
					KeyPressed(key->code);
			}

			if (!running) break;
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
