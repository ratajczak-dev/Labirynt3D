#pragma once
#include <vector>
#include <string>
#include <glm/glm.hpp>

using namespace std;

struct MapData {
    vector<glm::vec3> wallPositions;
    glm::vec3 startPosition;
    int columns = 0;
    int rows = 0;
};

MapData readCubePositions(const string& path, float spacing = 1.0f);