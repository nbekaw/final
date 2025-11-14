// main.cpp
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <vector>
#include <iostream>
#include <cstdlib>
#include <ctime>
#include "shader.h"
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#define MINIAUDIO_IMPLEMENTATION
#include "miniaudio.h"

using namespace std;
using namespace glm;

ma_engine audioEngine;
ma_sound bgmSound;
ma_sound eatSound;
ma_sound deathSound;
ma_sound levelUpSound;

double lastFPSUpdate = 0.0;
int frameCount = 0;
char fpsText[32] = "FPS: 0";

unsigned int wormDiffuse, wormNormal, foodDiffuse, foodNormal;
unsigned int floorDiffuse, floorNormal;
unsigned int floorTextures[3];
const unsigned int SCR_WIDTH = 1024, SCR_HEIGHT = 768;

vec3 cameraOffset = vec3(0.0f, 14.0f, 10.0f);
vec3 cameraUp = vec3(0.0f, 1.0f, 0.0f);

struct Segment { vec3 pos; };
vector<Segment> worm;
vec3 direction = vec3(1.0f, 0.0f, 0.0f);
float moveTimer = 0.0f;
float moveSpeed = 0.08f;

int gridSize = 48;
vector<vec3> foodPositions;
int currentLevel = 1;
int foodsCollected = 0;

float deltaTime = 0.0f, lastFrame = 0.0f;

void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
    glViewport(0, 0, width, height);
}

void processInput(GLFWwindow* window) {
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) direction = vec3( 0, 0, -1);
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) direction = vec3( 0, 0,  1);
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) direction = vec3(-1, 0,  0);
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) direction = vec3( 1, 0,  0);
}

void spawnFood() {
    foodPositions.clear();
    int range = gridSize - 1;
    for (int i = 0; i < 6; ++i) {
        int x = (rand() % range) - range / 2;
        int z = (rand() % range) - range / 2;
        foodPositions.emplace_back(x, 0.0f, z);
    }
}

bool checkSelfCollision(vec3 pos) {
    for (const auto& s : worm) {
        if (length(s.pos - pos) < 0.8f) return true;
    }
    return false;
}

unsigned int loadTexture(const char* path) {
    unsigned int texID;
    glGenTextures(1, &texID);
    glBindTexture(GL_TEXTURE_2D, texID);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    int w, h, n;
    stbi_set_flip_vertically_on_load(true);
    unsigned char* data = stbi_load(path, &w, &h, &n, 0);
    if (data) {
        GLenum format = (n == 4) ? GL_RGBA : GL_RGB;
        glTexImage2D(GL_TEXTURE_2D, 0, format, w, h, 0, format, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);
    } else {
        cout << "Failed to load texture: " << path << endl;
    }
    stbi_image_free(data);
    return texID;
}

void drawCube(unsigned int diffuse, unsigned int normalMap) {
    static unsigned int VAO = 0, VBO = 0;
    if (!VAO) {
        float vertices[] = {
            -0.5f, -0.5f, -0.5f,  0.0f,  0.0f, -1.0f,  0.0f, 0.0f,  -1.0f, 0.0f, 0.0f,
             0.5f, -0.5f, -0.5f,  0.0f,  0.0f, -1.0f,  1.0f, 0.0f,  -1.0f, 0.0f, 0.0f,
             0.5f,  0.5f, -0.5f,  0.0f,  0.0f, -1.0f,  1.0f, 1.0f,  -1.0f, 0.0f, 0.0f,
             0.5f,  0.5f, -0.5f,  0.0f,  0.0f, -1.0f,  1.0f, 1.0f,  -1.0f, 0.0f, 0.0f,
            -0.5f,  0.5f, -0.5f,  0.0f,  0.0f, -1.0f,  0.0f, 1.0f,  -1.0f, 0.0f, 0.0f,
            -0.5f, -0.5f, -0.5f,  0.0f,  0.0f, -1.0f,  0.0f, 0.0f,  -1.0f, 0.0f, 0.0f,

            -0.5f, -0.5f,  0.5f,  0.0f,  0.0f,  1.0f,  0.0f, 0.0f,   1.0f, 0.0f, 0.0f,
             0.5f, -0.5f,  0.5f,  0.0f,  0.0f,  1.0f,  1.0f, 0.0f,   1.0f, 0.0f, 0.0f,
             0.5f,  0.5f,  0.5f,  0.0f,  0.0f,  1.0f,  1.0f, 1.0f,   1.0f, 0.0f, 0.0f,
             0.5f,  0.5f,  0.5f,  0.0f,  0.0f,  1.0f,  1.0f, 1.0f,   1.0f, 0.0f, 0.0f,
            -0.5f,  0.5f,  0.5f,  0.0f,  0.0f,  1.0f,  0.0f, 1.0f,   1.0f, 0.0f, 0.0f,
            -0.5f, -0.5f,  0.5f,  0.0f,  0.0f,  1.0f,  0.0f, 0.0f,   1.0f, 0.0f, 0.0f,

            -0.5f,  0.5f,  0.5f, -1.0f,  0.0f,  0.0f,  1.0f, 0.0f,   0.0f, 1.0f, 0.0f,
            -0.5f,  0.5f, -0.5f, -1.0f,  0.0f,  0.0f,  1.0f, 1.0f,   0.0f, 1.0f, 0.0f,
            -0.5f, -0.5f, -0.5f, -1.0f,  0.0f,  0.0f,  0.0f, 1.0f,   0.0f, 1.0f, 0.0f,
            -0.5f, -0.5f, -0.5f, -1.0f,  0.0f,  0.0f,  0.0f, 1.0f,   0.0f, 1.0f, 0.0f,
            -0.5f, -0.5f,  0.5f, -1.0f,  0.0f,  0.0f,  0.0f, 0.0f,   0.0f, 1.0f, 0.0f,
            -0.5f,  0.5f,  0.5f, -1.0f,  0.0f,  0.0f,  1.0f, 0.0f,   0.0f, 1.0f, 0.0f,

             0.5f,  0.5f,  0.5f,  1.0f,  0.0f,  0.0f,  1.0f, 0.0f,   0.0f,-1.0f, 0.0f,
             0.5f,  0.5f, -0.5f,  1.0f,  0.0f,  0.0f,  1.0f, 1.0f,   0.0f,-1.0f, 0.0f,
             0.5f, -0.5f, -0.5f,  1.0f,  0.0f,  0.0f,  0.0f, 1.0f,   0.0f,-1.0f, 0.0f,
             0.5f, -0.5f, -0.5f,  1.0f,  0.0f,  0.0f,  0.0f, 1.0f,   0.0f,-1.0f, 0.0f,
             0.5f, -0.5f,  0.5f,  1.0f,  0.0f,  0.0f,  0.0f, 0.0f,   0.0f,-1.0f, 0.0f,
             0.5f,  0.5f,  0.5f,  1.0f,  0.0f,  0.0f,  1.0f, 0.0f,   0.0f,-1.0f, 0.0f,

            -0.5f, -0.5f, -0.5f,  0.0f, -1.0f,  0.0f,  0.0f, 1.0f,  -1.0f, 0.0f, 0.0f,
             0.5f, -0.5f, -0.5f,  0.0f, -1.0f,  0.0f,  1.0f, 1.0f,  -1.0f, 0.0f, 0.0f,
             0.5f, -0.5f,  0.5f,  0.0f, -1.0f,  0.0f,  1.0f, 0.0f,  -1.0f, 0.0f, 0.0f,
             0.5f, -0.5f,  0.5f,  0.0f, -1.0f,  0.0f,  1.0f, 0.0f,  -1.0f, 0.0f, 0.0f,
            -0.5f, -0.5f,  0.5f,  0.0f, -1.0f,  0.0f,  0.0f, 0.0f,  -1.0f, 0.0f, 0.0f,
            -0.5f, -0.5f, -0.5f,  0.0f, -1.0f,  0.0f,  0.0f, 1.0f,  -1.0f, 0.0f, 0.0f,

            -0.5f,  0.5f, -0.5f,  0.0f,  1.0f,  0.0f,  0.0f, 1.0f,   1.0f, 0.0f, 0.0f,
             0.5f,  0.5f, -0.5f,  0.0f,  1.0f,  0.0f,  1.0f, 1.0f,   1.0f, 0.0f, 0.0f,
             0.5f,  0.5f,  0.5f,  0.0f,  1.0f,  0.0f,  1.0f, 0.0f,   1.0f, 0.0f, 0.0f,
             0.5f,  0.5f,  0.5f,  0.0f,  1.0f,  0.0f,  1.0f, 0.0f,   1.0f, 0.0f, 0.0f,
            -0.5f,  0.5f,  0.5f,  0.0f,  1.0f,  0.0f,  0.0f, 0.0f,   1.0f, 0.0f, 0.0f,
            -0.5f,  0.5f, -0.5f,  0.0f,  1.0f,  0.0f,  0.0f, 1.0f,   1.0f, 0.0f, 0.0f
        };

        glGenVertexArrays(1, &VAO);
        glGenBuffers(1, &VBO);
        glBindVertexArray(VAO);
        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

        GLsizei stride = 11 * sizeof(float);
        glEnableVertexAttribArray(0); glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, (void*)0);
        glEnableVertexAttribArray(1); glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride, (void*)(3*sizeof(float)));
        glEnableVertexAttribArray(2); glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, stride, (void*)(6*sizeof(float)));
        glEnableVertexAttribArray(3); glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, stride, (void*)(8*sizeof(float)));
    }

    glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, diffuse);
    glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, normalMap);
    glBindVertexArray(VAO);
    glDrawArrays(GL_TRIANGLES, 0, 36);
}

void drawFloor() {
    static unsigned int VAO = 0, VBO = 0;
    if (!VAO) {
        float s = gridSize / 2.0f;
        float vertices[] = {
            -s, -0.3f, -s,  0,1,0,  0,0,  1,0,0,
             s, -0.3f, -s,  0,1,0, 10,0,  1,0,0,
             s, -0.3f,  s,  0,1,0, 10,10, 1,0,0,
             s, -0.3f,  s,  0,1,0, 10,10, 1,0,0,
            -s, -0.3f,  s,  0,1,0,  0,10, 1,0,0,
            -s, -0.3f, -s,  0,1,0,  0,0,  1,0,0
        };
        glGenVertexArrays(1, &VAO);
        glGenBuffers(1, &VBO);
        glBindVertexArray(VAO);
        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
        GLsizei stride = 11 * sizeof(float);
        glEnableVertexAttribArray(0); glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,stride,(void*)0);
        glEnableVertexAttribArray(1); glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,stride,(void*)(3*sizeof(float)));
        glEnableVertexAttribArray(2); glVertexAttribPointer(2,2,GL_FLOAT,GL_FALSE,stride,(void*)(6*sizeof(float)));
        glEnableVertexAttribArray(3); glVertexAttribPointer(3,3,GL_FLOAT,GL_FALSE,stride,(void*)(8*sizeof(float)));
    }
    glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, floorDiffuse);
    glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, floorNormal);
    glBindVertexArray(VAO);
    glDrawArrays(GL_TRIANGLES, 0, 6);
}

int main() {
    srand(time(nullptr));
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "Worm Game 3D - Enhanced", nullptr, nullptr);
    if (!window) { cerr << "Failed to create window\n"; return -1; }
    glfwMakeContextCurrent(window);

    if(ma_engine_init(NULL, &audioEngine) != MA_SUCCESS) { cerr << "Failed to init audio engine\n"; return -1; }
    ma_sound_init_from_file(&audioEngine, "assets/sounds/bgm.wav", 1, NULL, NULL, &bgmSound);
    ma_sound_init_from_file(&audioEngine, "assets/sounds/eat.mp3", 0, NULL, NULL, &eatSound);
    ma_sound_init_from_file(&audioEngine, "assets/sounds/death.wav", 0, NULL, NULL, &deathSound);
    ma_sound_init_from_file(&audioEngine, "assets/sounds/levelup.mp3", 0, NULL, NULL, &levelUpSound);

    ma_sound_start(&bgmSound);

    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glewInit();
    glfwSwapInterval(1);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glClearDepth(1.0f); 
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    wormDiffuse  = loadTexture("assets/textures/worm_diffuse.png");
    wormNormal   = loadTexture("assets/textures/worm_normal.png");
    foodDiffuse  = loadTexture("assets/textures/food_diffuse.jpg");
    foodNormal   = loadTexture("assets/textures/food_normal.jpg");
    floorDiffuse = loadTexture("assets/textures/ground_diffuse.jpg");
    floorNormal  = loadTexture("assets/textures/ground_normal.jpg");

    floorTextures[0] = floorDiffuse;
    floorTextures[1] = loadTexture("assets/textures/ground_diffuse2.jpg");
    floorTextures[2] = loadTexture("assets/textures/ground_diffuse3.jpg");

    Shader normalShader("shaders/normalmap.vert", "shaders/normalmap.frag");

    normalShader.use();
    normalShader.setInt("diffuseMap", 0);
    normalShader.setInt("normalMap", 1);

    worm.push_back({vec3(0,0,0)});
    spawnFood();

    while (!glfwWindowShouldClose(window)) {
        float currentTime = glfwGetTime();
        deltaTime = currentTime - lastFrame;
        lastFrame = currentTime;

        frameCount++;
        if (currentTime - lastFPSUpdate >= 1.0) {
            sprintf(fpsText, "FPS: %d", frameCount);
            glfwSetWindowTitle(window, fpsText);
            frameCount = 0;
            lastFPSUpdate = currentTime;
        }

        processInput(window);

        if (!worm.empty()) {
            moveTimer += deltaTime;
            if (moveTimer >= moveSpeed) {
                moveTimer = 0.0f;
                vec3 newHead = worm[0].pos + direction;

                if (abs(newHead.x) >= gridSize/2 || abs(newHead.z) >= gridSize/2 || checkSelfCollision(newHead)) {
                    ma_sound_start(&deathSound);
                    worm = {{vec3(0,0,0)}};
                    spawnFood();
                    currentLevel = 1;
                    foodsCollected = 0;
                    floorDiffuse = floorTextures[0];
                } else {
                    worm.insert(worm.begin(), {newHead});
                    bool ate = false;
        for (auto it = foodPositions.begin(); it != foodPositions.end(); ) {
            if (length(newHead - *it) < 0.7f) {
                it = foodPositions.erase(it);
                ate = true;
                foodsCollected++;
                ma_sound_start(&eatSound);

                int x = (rand() % (gridSize-1)) - (gridSize/2);
                int z = (rand() % (gridSize-1)) - (gridSize/2);
                foodPositions.emplace_back(vec3(x, 0.0f, z));
            } else ++it;
        }

    if (foodsCollected >= 10) {
        currentLevel++;
        foodsCollected = 0;
        ma_sound_start(&levelUpSound);

        int mapIndex = (currentLevel - 1) % 3;
        floorDiffuse = floorTextures[mapIndex];
    }

                    if (!ate && worm.size() > 10 + currentLevel * 3) worm.pop_back();
                }
            }
        }


        vec3 headPos = worm.empty() ? vec3(0,0,0) : worm[0].pos;
        vec3 cameraPos = headPos + cameraOffset;

        mat4 view = lookAt(cameraPos, headPos, cameraUp);
        mat4 proj = perspective(radians(50.0f), (float)SCR_WIDTH/SCR_HEIGHT, 0.1f, 100.0f);

        glClearColor(0.06f, 0.1f, 0.16f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        normalShader.use();
        normalShader.setMat4("view", value_ptr(view));
        normalShader.setMat4("proj", value_ptr(proj));
        normalShader.setVec3("lightPos", 10.0f, 20.0f, 10.0f);
        normalShader.setVec3("viewPos", cameraPos.x, cameraPos.y, cameraPos.z);

        mat4 floorModel = mat4(1.0f);
        normalShader.setMat4("model", value_ptr(floorModel));
        drawFloor();

        for (const auto& s : worm) {
            mat4 model = translate(mat4(1.0f), s.pos) * scale(mat4(1.0f), vec3(1.0f));
            normalShader.setMat4("model", value_ptr(model));
            drawCube(wormDiffuse, wormNormal);
        }

        for (const auto& f : foodPositions) {
            mat4 model = translate(mat4(1.0f), f) * scale(mat4(1.0f), vec3(0.55f));
            normalShader.setMat4("model", value_ptr(model));
            drawCube(foodDiffuse, foodNormal);
        }

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}
