#pragma once

#include <array>
#include <vector>

struct Vertex
{
    std::array<float, 3> position;
    std::array<float, 3> color;
};

std::vector<Vertex> makeTetrahedron();
std::vector<Vertex> makeCube();
std::vector<Vertex> makeCircle();
