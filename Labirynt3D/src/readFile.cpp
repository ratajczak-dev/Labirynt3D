#include "../headers/readFile.h"
#include <fstream>
#include <iostream>


MapData readCubePositions(const string& path, float spacing) {

    MapData result;
    result.startPosition = glm::vec3(spacing, 0.5f, spacing); // wartość domyślna, gdyby zabrakło 'S' w pliku
    ifstream file(path);
    if (!file.is_open()) {
        cout << "Nie mozna otworzyc pliku mapy: " << path << endl;
        return result;
    }

    string line;
    int y = 0;

    while (getline(file, line)) {
        result.columns = max(result.columns, (int)line.size());
        for (int x = 0; x < (int)line.size(); x++) {
            if (line[x] == '1') {
                result.wallPositions.push_back(glm::vec3(x * spacing, 0.0f, y * spacing));
            }
            else if (line[x] == 'S') {
                result.startPosition = glm::vec3(x * spacing, 0.5f, y * spacing);
            }
        }
        y++;
    }
    result.rows = y;
    return result;
}