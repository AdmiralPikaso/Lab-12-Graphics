#include "GradientShapes.h"

#include <SFML/OpenGL.hpp>
#include <stdexcept>
#include <string>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

std::vector<Vertex> makeCube()
{
    constexpr float s = 0.5f;
    const Vertex black{ { s, -s, -s }, { 0.0f, 0.0f, 0.0f } };
    const Vertex red{ { -s, -s, -s }, { 1.0f, 0.0f, 0.0f } };
    const Vertex green{ { s, s, -s }, { 0.0f, 1.0f, 0.0f } };
    const Vertex blue{ { s, -s, s }, { 0.0f, 0.0f, 1.0f } };
    const Vertex yellow{ { -s, s, -s }, { 1.0f, 1.0f, 0.0f } };
    const Vertex magenta{ { -s, -s, s }, { 1.0f, 0.0f, 1.0f } };
    const Vertex cyan{ { s, s, s }, { 0.0f, 1.0f, 1.0f } };
    const Vertex white{ { -s, s, s }, { 1.0f, 1.0f, 1.0f } };

    std::vector<Vertex> vertices;
    vertices.reserve(36);

    auto addFace = [&](Vertex a, Vertex b, Vertex c, Vertex d)
    {
        a.texCoord = { 0, 0 };
        b.texCoord = { 1, 0 };
        c.texCoord = { 1, 1 };
        d.texCoord = { 0, 1 };
        vertices.insert(vertices.end(), { a, b, c, a, c, d });
    };

    addFace(red, yellow, white, magenta);
    addFace(black, blue, cyan, green);
    addFace(black, red, magenta, blue);
    addFace(green, cyan, white, yellow);
    addFace(black, green, yellow, red);
    addFace(blue, magenta, white, cyan);
    return vertices;
}

GLuint createCubeTexture()
{
    constexpr int size = 8;
    GLubyte pixels[size][size][3];
    for (int y = 0; y < size; ++y)
    {
        for (int x = 0; x < size; ++x)
        {
            const GLubyte shade = (x + y) % 2 == 0 ? 255 : 40;
            for (auto& channel : pixels[y][x])
                channel = shade;
        }
    }

    GLuint texture;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, size, size, 0, GL_RGB, GL_UNSIGNED_BYTE, pixels);
    return texture;
}

GLuint createSecondCubeTexture(const char* path)
{
    stbi_set_flip_vertically_on_load(1);

    int width = 0;
    int height = 0;
    int channels = 0;
    stbi_uc* pixels = stbi_load(path, &width, &height, &channels, 4);
    if (!pixels)
        throw std::runtime_error(std::string("Could not load texture image: ") + path
            + " (" + stbi_failure_reason() + ")");

    GLuint texture;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    stbi_image_free(pixels);
    return texture;
}
