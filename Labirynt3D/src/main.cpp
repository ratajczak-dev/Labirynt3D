#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include "../headers/shader.h"
#include "../headers/stb_image.h"

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "../headers/readFile.h"

using namespace std;

// Zmienne wykorzystywane do sterowania kamerą.
glm::vec3 cameraPos = glm::vec3(0.0f, 0.0f, 3.0f); // Pozycja zostanie ustawiona na podstawie danych mapy.
glm::vec3 cameraFront = glm::vec3(0.0f, 0.0f, -1.0f);
glm::vec3 cameraUp = glm::vec3(0.0f, 1.0f, 0.0f);

float deltaTime = 0.0f; // Czas między kolejnymi klatkami.
float lastFrame = 0.0f; // Czas wyrenderowania poprzedniej klatki.
float lastX = 400, lastY = 300;

bool firstMouse = true;
float yaw = -90.0f; // Początkowy kierunek patrzenia kamery wzdłuż osi -Z.
float pitch = 0.0f;

// Kolizje
vector<glm::vec3> cubePositions; // Pozycje wszystkich ścian labiryntu.
const glm::vec3 WALL_SCALE = glm::vec3(5.0f, 7.0f, 5.0f); // Wymiary ścian wykorzystywane przy sprawdzaniu kolizji.

// AABB (Axis-Aligned Bounding Box) opisuje obszar zajmowany przez obiekt.
struct AABB {
    glm::vec3 min; // Minimalne współrzędne obszaru na osiach X, Y i Z.
    glm::vec3 max; // Maksymalne współrzędne obszaru na osiach X, Y i Z.
};

// Gracz i ściany są reprezentowani przez niewidoczne prostopadłościany.

// Sprawdza, czy dwa obszary AABB przecinają się na wszystkich trzech osiach.
bool CheckAABB(const AABB& a, const AABB& b) {
    bool collisionX = a.max.x >= b.min.x && a.min.x <= b.max.x;
    bool collisionY = a.max.y >= b.min.y && a.min.y <= b.max.y;
    bool collisionZ = a.max.z >= b.min.z && a.min.z <= b.max.z;
    return collisionX && collisionY && collisionZ;
}

// Sprawdza, czy gracz w podanej pozycji będzie kolidował ze ścianą.
bool CheckCollisionAtPos(const glm::vec3& testPos) {
    float radius = 0.4f; // Promień obszaru kolizji gracza.
    AABB playerBox = {
       testPos - glm::vec3(radius, 1.0f, radius),
       testPos + glm::vec3(radius, 1.0f, radius)
    };

    glm::vec3 halfWall = WALL_SCALE * 0.5f;

    for (const auto& wallPos : cubePositions) {
       AABB wallBox = {
          wallPos - halfWall,
          wallPos + halfWall
       };

       if (CheckAABB(playerBox, wallBox)) {
          return true; // Wykryto kolizję ze ścianą.
       }
    }
    return false;
}

// Dopasowuje obszar renderowania do aktualnego rozmiaru okna.
void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
    glViewport(0, 0, width, height);
}

// Obsługuje sterowanie i ruch kamery.
void processInput(GLFWwindow* window) {
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
       glfwSetWindowShouldClose(window, true);

    float cameraSpeed = 10.0f * deltaTime;
    if (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS)
       cameraSpeed = 20.0f * deltaTime;

    glm::vec3 frontFlat = glm::normalize(glm::vec3(cameraFront.x, 0.0f, cameraFront.z));
    glm::vec3 rightFlat = glm::normalize(glm::cross(frontFlat, cameraUp));

    glm::vec3 moveDir = glm::vec3(0.0f);

    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) moveDir += frontFlat;
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) moveDir -= frontFlat;
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) moveDir -= rightFlat;
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) moveDir += rightFlat;

    if (glm::length(moveDir) > 0.0f) {
       moveDir = glm::normalize(moveDir) * cameraSpeed;

       // Najpierw sprawdzamy, czy gracz może znaleźć się w nowej pozycji.
       glm::vec3 nextPos = cameraPos + moveDir;

       // Aktualizujemy pozycję tylko wtedy, gdy nie występuje kolizja.
       if (!CheckCollisionAtPos(nextPos)) {
          cameraPos = nextPos;
       } else {
          // Przy kolizji sprawdzamy osobno możliwość ruchu wzdłuż osi X i Z.

          // Dzięki temu gracz może przesuwać się wzdłuż ściany, zamiast całkowicie się zatrzymać.
          glm::vec3 nextPosX = cameraPos + glm::vec3(moveDir.x, 0.0f, 0.0f);
          if (!CheckCollisionAtPos(nextPosX)) cameraPos.x = nextPosX.x;

          glm::vec3 nextPosZ = cameraPos + glm::vec3(0.0f, 0.0f, moveDir.z);
          if (!CheckCollisionAtPos(nextPosZ)) cameraPos.z = nextPosZ.z;
       }
    }
}

// Zmienia kierunek patrzenia kamery na podstawie ruchu myszy.
void mouse_callback(GLFWwindow* window, double xpos, double ypos) {
    if (firstMouse) {
       lastX = xpos;
       lastY = ypos;
       firstMouse = false;
    }

    float xoffset = xpos - lastX;
    float yoffset = lastY - ypos;
    lastX = xpos;
    lastY = ypos;

    float sensitivity = 0.1f;
    xoffset *= sensitivity;
    yoffset *= sensitivity;

    yaw += xoffset;
    pitch += yoffset;

    if (pitch > 89.0f)
       pitch = 89.0f;
    if (pitch < -89.0f)
       pitch = -89.0f;

    glm::vec3 direction;
    direction.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
    direction.y = sin(glm::radians(pitch));
    direction.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));

    cameraFront = glm::normalize(direction);
}

int main() {

    // Inicjalizacja GLFW i ustawienie parametrów kontekstu OpenGL.
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE); // Ustawienie wymagane przy tworzeniu kontekstu OpenGL na macOS.

    // Utworzenie okna aplikacji.
    GLFWwindow* window = glfwCreateWindow(800, 600, "Labirynt", NULL, NULL);
    if (window == NULL) {
       cout << "Failed to create GLFW window" << endl;
       glfwTerminate();
       return -1;
    }

    glfwMakeContextCurrent(window);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
       cout << "Failed to initialize GLAD" << endl;
       return -1;
    }

    // Ustawienie obszaru renderowania zgodnie z rozmiarem bufora okna.
    int display_w, display_h;
    glfwGetFramebufferSize(window, &display_w, &display_h);
    glViewport(0, 0, display_w, display_h);

    // Rejestracja funkcji obsługującej zmianę rozmiaru okna.
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

    // Wierzchołki sześcianu wykorzystywanego do budowania ścian labiryntu.
    float vertices[] = {
       -0.5f, -0.5f, -0.5f, 0.0f, 0.0f,
       0.5f, -0.5f, -0.5f, 1.0f, 0.0f,
       0.5f, 0.5f, -0.5f, 1.0f, 1.0f,

       0.5f, 0.5f, -0.5f, 1.0f, 1.0f,
       -0.5f, 0.5f, -0.5f, 0.0f, 1.0f,
       -0.5f, -0.5f, -0.5f, 0.0f, 0.0f,

       -0.5f, -0.5f, 0.5f, 0.0f, 0.0f,
       0.5f, -0.5f, 0.5f, 1.0f, 0.0f,
       0.5f, 0.5f, 0.5f, 1.0f, 1.0f,

       0.5f, 0.5f, 0.5f, 1.0f, 1.0f,
       -0.5f, 0.5f, 0.5f, 0.0f, 1.0f,
       -0.5f, -0.5f, 0.5f, 0.0f, 0.0f,

       -0.5f, 0.5f, 0.5f, 1.0f, 0.0f,
       -0.5f, 0.5f, -0.5f, 1.0f, 1.0f,
       -0.5f, -0.5f, -0.5f, 0.0f, 1.0f,

       -0.5f, -0.5f, -0.5f, 0.0f, 1.0f,
       -0.5f, -0.5f, 0.5f, 0.0f, 0.0f,
       -0.5f, 0.5f, 0.5f, 1.0f, 0.0f,

       0.5f, 0.5f, 0.5f, 1.0f, 0.0f,
       0.5f, 0.5f, -0.5f, 1.0f, 1.0f,
       0.5f, -0.5f, -0.5f, 0.0f, 1.0f,

       0.5f, -0.5f, -0.5f, 0.0f, 1.0f,
       0.5f, -0.5f, 0.5f, 0.0f, 0.0f,
       0.5f, 0.5f, 0.5f, 1.0f, 0.0f,

       -0.5f, -0.5f, -0.5f, 0.0f, 1.0f,
       0.5f, -0.5f, -0.5f, 1.0f, 1.0f,
       0.5f, -0.5f, 0.5f, 1.0f, 0.0f,

       0.5f, -0.5f, 0.5f, 1.0f, 0.0f,
       -0.5f, -0.5f, 0.5f, 0.0f, 0.0f,
       -0.5f, -0.5f, -0.5f, 0.0f, 1.0f,

       -0.5f, 0.5f, -0.5f, 0.0f, 1.0f,
       0.5f, 0.5f, -0.5f, 1.0f, 1.0f,
       0.5f, 0.5f, 0.5f, 1.0f, 0.0f,

       0.5f, 0.5f, 0.5f, 1.0f, 0.0f,
       -0.5f, 0.5f, 0.5f, 0.0f, 0.0f,
       -0.5f, 0.5f, -0.5f, 0.0f, 1.0f
    };

    // Wierzchołki płaszczyzny wykorzystywanej do narysowania podłogi i sufitu.
    float floorVertices[] = {
       0.0f, 0.0f, 0.0f,          0.0f, 0.0f,
       1.0f, 0.0f, 0.0f,          1.0f, 0.0f,
       1.0f, 0.0f, 1.0f,          1.0f, 1.0f,
       1.0f, 0.0f, 1.0f,          1.0f, 1.0f,
       0.0f, 0.0f, 1.0f,          0.0f, 1.0f,
       0.0f, 0.0f, 0.0f,          0.0f, 0.0f
    };

    // Przygotowanie buforów i atrybutów wierzchołków ścian.
    unsigned int VBO;
    glGenBuffers(1, &VBO);
   Shader ourShader("shaders/shader.vs", "shaders/shader.fs");

    unsigned int VAO;
    glGenVertexArrays(1, &VAO);

    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    // Wczytanie tekstury ścian.
    unsigned int texture;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    int width, height, nrChannels;
    unsigned char* data = stbi_load("textures/walls_texture.jpg", &width, &height, &nrChannels, 0);

    if (data) {
       glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, data);
       glGenerateMipmap(GL_TEXTURE_2D);
    }
    else {
       cout << "Failed to load texture" << endl;
    }

    stbi_image_free(data);

    // Ustawienia projekcji sceny.
    glm::mat4 projection;
    projection = glm::perspective(glm::radians(45.0f), 800.0f / 600.0f, 0.1f, 100.0f);

    glEnable(GL_DEPTH_TEST);

    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    float spacing = 5.0f;
   MapData mapData = readCubePositions("map/map1.txt", spacing);

    cubePositions = mapData.wallPositions;

    // Ustawienie pozycji początkowej kamery odczytanej z pliku mapy.
    cameraPos = mapData.startPosition;

    glfwSetCursorPosCallback(window, mouse_callback);

    // Osobny bufor wierzchołków dla podłogi i sufitu.
    unsigned int floorVBO, floorVAO;
    glGenVertexArrays(1, &floorVAO);
    glGenBuffers(1, &floorVBO);

    glBindVertexArray(floorVAO);
    glBindBuffer(GL_ARRAY_BUFFER, floorVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(floorVertices), floorVertices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    // Wczytanie tekstury podłogi.
    unsigned int floorTexture;
    glGenTextures(1, &floorTexture);
    glBindTexture(GL_TEXTURE_2D, floorTexture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    int fw, fh, fc;
    unsigned char* floorData = stbi_load("textures/floor.jpg", &fw, &fh, &fc, 0);
    if (floorData) {
       glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, fw, fh, 0, GL_RGB, GL_UNSIGNED_BYTE, floorData);
       glGenerateMipmap(GL_TEXTURE_2D);
    }
    else {
       cout << "Failed to load floor texture" << endl;
    }
    stbi_image_free(floorData);

    // Główna pętla programu.
    while(!glfwWindowShouldClose(window)) {

       float currentFrame = glfwGetTime();
       deltaTime = currentFrame - lastFrame;
       lastFrame = currentFrame;

       // Obsługa sterowania.
       processInput(window);

       // Przygotowanie sceny do renderowania.
       glClearColor(0.2f, 0.3f, 0.3f, 1.0f);
       glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

       ourShader.use();

       // Macierz widoku określa położenie i kierunek patrzenia kamery.
       glm::mat4 view;
       view = glm::lookAt(cameraPos, cameraPos + cameraFront, cameraUp);

       int viewLoc = glGetUniformLocation(ourShader.ID, "view");
       glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));

       int projectionLoc = glGetUniformLocation(ourShader.ID, "projection");
       glUniformMatrix4fv(projectionLoc, 1, GL_FALSE, glm::value_ptr(projection));

       glBindTexture(GL_TEXTURE_2D, texture);

       // Rysowanie ścian na podstawie pozycji odczytanych z pliku mapy.
       glBindVertexArray(VAO);
       for (unsigned int i = 0; i < cubePositions.size(); i++)
       {
          glm::mat4 model = glm::mat4(1.0f);
          model = glm::translate(model, cubePositions[i]);
          model = glm::scale(model, glm::vec3(5.0f, 7.0f, 5.0f)); // Dopasowanie sześcianu do wymiarów ściany.
          ourShader.setMat4("model", model);
          glDrawArrays(GL_TRIANGLES, 0, 36);
       }

       // Renderowanie podłogi.
       glBindVertexArray(floorVAO);
       glBindTexture(GL_TEXTURE_2D, floorTexture);

       glm::mat4 floorModel = glm::mat4(1.0f);
       floorModel = glm::translate(floorModel, glm::vec3(0.0f, -3.0f, 0.0f));
       floorModel = glm::scale(floorModel, glm::vec3(mapData.columns * spacing, 1.0f, mapData.rows * spacing));
       ourShader.setMat4("model", floorModel);
       glDrawArrays(GL_TRIANGLES, 0, 6);

       // Renderowanie sufitu.
       glm::mat4 ceilingModel = glm::mat4(1.0f);
       ceilingModel = glm::translate(ceilingModel, glm::vec3(0.0f, 3.0f, 0.0f)); // Położenie sufitu odpowiada połowie wysokości ścian.
       ceilingModel = glm::scale(ceilingModel, glm::vec3(mapData.columns * spacing, 1.0f, mapData.rows * spacing));
       ourShader.setMat4("model", ceilingModel);
       glDrawArrays(GL_TRIANGLES, 0, 6);

       glBindVertexArray(0);

       glfwSwapBuffers(window); // Wyświetlenie gotowej klatki.
       glfwPollEvents(); // Obsługa zdarzeń, np. ruchu myszy i naciśnięć klawiszy.
    }

    // Zakończenie działania GLFW.
    glfwTerminate();
    return 0;
}