#include "GradientShapes.h"

#include <cmath>

namespace
{
    constexpr float pi = 3.14159265358979323846f;
    constexpr int circleSegments = 120;

    // HSV with saturation and value equal to 1.
    std::array<float, 3> hsvToRgb(float hue)
    {
        const float h = (hue - std::floor(hue)) * 6.0f;
        const int sector = static_cast<int>(h);
        const float fraction = h - sector;

        switch (sector)
        {
        case 0: return { 1.0f, fraction, 0.0f };
        case 1: return { 1.0f - fraction, 1.0f, 0.0f };
        case 2: return { 0.0f, 1.0f, fraction };
        case 3: return { 0.0f, 1.0f - fraction, 1.0f };
        case 4: return { fraction, 0.0f, 1.0f };
        default: return { 1.0f, 0.0f, 1.0f - fraction };
        }
    }
}

std::vector<Vertex> makeTetrahedron()
{
    constexpr float radius = 0.75f;
    const float halfHeight = radius * std::sqrt(3.0f) / 2.0f;
    const float baseZ = -radius * std::sqrt(2.0f) / 4.0f;

    const Vertex red{ { -radius, 0.0f, baseZ }, { 1.0f, 0.0f, 0.0f } };
    const Vertex green{ { radius / 2.0f, -halfHeight, baseZ }, { 0.0f, 1.0f, 0.0f } };
    const Vertex blue{ { radius / 2.0f, halfHeight, baseZ }, { 0.0f, 0.0f, 1.0f } };
    const Vertex white{ { 0.0f, 0.0f, -3.0f * baseZ }, { 1.0f, 1.0f, 1.0f } };

    return {
        red, blue, green,
        red, green, white,
        green, blue, white,
        blue, red, white
    };
}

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

    return {
        // Each face is made of two triangles.
        red, yellow, white, red, white, magenta,
        black, blue, cyan, black, cyan, green,
        black, red, magenta, black, magenta, blue,
        green, cyan, white, green, white, yellow,
        black, green, yellow, black, yellow, red,
        blue, magenta, white, blue, white, cyan
    };
}

std::vector<Vertex> makeCircle()
{
    constexpr float radius = 0.8f;
    std::vector<Vertex> vertices;
    vertices.reserve(circleSegments + 2);
    vertices.push_back({ { 0.0f, 0.0f, 0.0f }, { 1.0f, 1.0f, 1.0f } });

    for (int i = 0; i < circleSegments; ++i)
    {
        const float hue = static_cast<float>(i) / circleSegments;
        const float angle = 2.0f * pi * hue;
        vertices.push_back({
            { radius * std::cos(angle), radius * std::sin(angle), 0.0f },
            hsvToRgb(hue)
        });
    }

    // Repeat the first point on the circumference to close the triangle fan.
    vertices.push_back(vertices[1]);
    return vertices;
}
