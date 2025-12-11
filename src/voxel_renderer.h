#pragma once
#include <glad/gl.h>

#include <SFML/Graphics.hpp>
#include <SFML/Window.hpp>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <vector>

#include "terrain.h"

struct Vertex {
    glm::vec3 position;
    glm::vec3 color;
    glm::vec3 normal;
};

class VoxelRenderer {
   private:
    GLuint VBO, EBO;
    GLuint shaderProgram;
    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;

    // Camera properties
    glm::vec3 cameraPos;
    glm::vec3 cameraFront;
    glm::vec3 cameraUp;
    float yaw, pitch;

    // View and projection matrices
    glm::mat4 view;
    glm::mat4 projection;

   public:
    VoxelRenderer();
    ~VoxelRenderer();

    bool initialize();
    void generateMesh(const TerrainGenerator& terrain);
    void render();
    void updateCamera(float deltaTime, const sf::Window& window);
    void handleMouseMovement(float xoffset, float yoffset);

   private:
    GLuint compileShader(const char* source, GLenum type);
    GLuint createShaderProgram();
    void addCubeFace(const glm::vec3& position, const glm::vec3& normal,
                     const glm::vec3& color, int faceIndex);
    glm::vec3 getBlockColor(int blockType);
    bool shouldRenderFace(const TerrainGenerator& terrain, int x, int y, int z,
                          int face);
};
