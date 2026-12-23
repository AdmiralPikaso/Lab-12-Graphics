#pragma once

#include <array>
#include <vector>

struct Vertex
{
    std::array<float, 3> position;
    std::array<float, 3> color;
    std::array<float, 2> texCoord{};
};

std::vector<Vertex> makeTetrahedron();
std::vector<Vertex> makeCube();
unsigned int createCubeTexture();
unsigned int createSecondCubeTexture(const char* path);
std::vector<Vertex> makeCircle();
