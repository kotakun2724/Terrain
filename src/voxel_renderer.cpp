#include "voxel_renderer.h"

#include <SFML/Window.hpp>
#include <iostream>

// Vertex shader source
const char* vertexShaderSource = R"(
#version 120
attribute vec3 aPos;
attribute vec3 aColor;
attribute vec3 aNormal;

varying vec3 FragPos;
varying vec3 Normal;
varying vec3 Color;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

void main() {
    FragPos = vec3(model * vec4(aPos, 1.0));
    Normal = mat3(model) * aNormal;
    Color = aColor;
    
    gl_Position = projection * view * vec4(FragPos, 1.0);
}
)";

// Fragment shader source
const char* fragmentShaderSource = R"(
#version 120
varying vec3 FragPos;
varying vec3 Normal;
varying vec3 Color;

uniform vec3 lightPos;
uniform vec3 viewPos;

void main() {
    // シンプルなライティング（フェイスベースの色を重視）
    float ambientStrength = 0.2;
    vec3 ambient = ambientStrength * Color;
    
    // 軽いディフューズライティング
    vec3 norm = normalize(Normal);
    vec3 lightDir = normalize(lightPos - FragPos);
    float diff = max(dot(norm, lightDir), 0.0) * 0.3;
    vec3 diffuse = diff * vec3(1.0, 1.0, 1.0);
    
    // フォグを軽減してクリアな表示
    float distance = length(viewPos - FragPos);
    float fogFactor = exp(-distance * 0.003);
    fogFactor = clamp(fogFactor, 0.5, 1.0);
    
    // フェイスカラーを主体とした計算
    vec3 result = Color + ambient + diffuse;
    result *= fogFactor;
    result = mix(vec3(0.7, 0.85, 1.0), result, fogFactor);
    
    gl_FragColor = vec4(result, 1.0);
}
)";

VoxelRenderer::VoxelRenderer()
    : VBO(0),
      EBO(0),
      shaderProgram(0),
      cameraPos(64.0f, 40.0f, 64.0f),
      cameraFront(0.0f, 0.0f, -1.0f),
      cameraUp(0.0f, 1.0f, 0.0f),
      yaw(-90.0f),
      pitch(0.0f) {}

VoxelRenderer::~VoxelRenderer() {
    if (VBO) glDeleteBuffers(1, &VBO);
    if (EBO) glDeleteBuffers(1, &EBO);
    if (shaderProgram) glDeleteProgram(shaderProgram);
}

bool VoxelRenderer::initialize() {
    // Create shader program
    shaderProgram = createShaderProgram();
    if (shaderProgram == 0) {
        return false;
    }

    // Generate buffers
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &EBO);

    // OpenGL設定
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glFrontFace(GL_CCW);

    // ポリゴンモードを確実にFILLに設定
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

    return true;
}

void VoxelRenderer::generateMesh(const TerrainGenerator& terrain) {
    vertices.clear();
    indices.clear();

    int vertexCount = 0;

    // Face directions: front, back, left, right, top, bottom
    glm::vec3 faceNormals[6] = {
        glm::vec3(0, 0, 1),   // front
        glm::vec3(0, 0, -1),  // back
        glm::vec3(-1, 0, 0),  // left
        glm::vec3(1, 0, 0),   // right
        glm::vec3(0, 1, 0),   // top
        glm::vec3(0, -1, 0)   // bottom
    };

    for (int x = 0; x < terrain.getWidth(); x++) {
        for (int y = 0; y < terrain.getHeight(); y++) {
            for (int z = 0; z < terrain.getDepth(); z++) {
                int blockType = terrain.getBlock(x, y, z);
                if (blockType == TerrainGenerator::AIR) continue;

                glm::vec3 blockPos(x, y, z);
                glm::vec3 color = getBlockColor(blockType);

                // Check each face
                for (int face = 0; face < 6; face++) {
                    if (shouldRenderFace(terrain, x, y, z, face)) {
                        addCubeFace(blockPos, faceNormals[face], color,
                                    vertexCount);
                        vertexCount += 4;
                    }
                }
            }
        }
    }

    // Upload mesh data to GPU
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex),
                 vertices.data(), GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int),
                 indices.data(), GL_STATIC_DRAW);

    std::cout << "Generated mesh with " << vertices.size() << " vertices and "
              << indices.size() << " indices" << std::endl;
}

void VoxelRenderer::render() {
    glUseProgram(shaderProgram);

    // Update matrices
    view = glm::lookAt(cameraPos, cameraPos + cameraFront, cameraUp);
    projection =
        glm::perspective(glm::radians(45.0f), 1200.0f / 800.0f, 0.1f, 1000.0f);
    glm::mat4 model = glm::mat4(1.0f);

    // Set uniforms
    GLint modelLoc = glGetUniformLocation(shaderProgram, "model");
    GLint viewLoc = glGetUniformLocation(shaderProgram, "view");
    GLint projLoc = glGetUniformLocation(shaderProgram, "projection");
    GLint lightPosLoc = glGetUniformLocation(shaderProgram, "lightPos");
    GLint viewPosLoc = glGetUniformLocation(shaderProgram, "viewPos");

    glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(model));
    glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(projLoc, 1, GL_FALSE, glm::value_ptr(projection));

    // Light position (sun-like lighting)
    glm::vec3 lightPos(100.0f, 100.0f, 100.0f);
    glUniform3fv(lightPosLoc, 1, glm::value_ptr(lightPos));
    glUniform3fv(viewPosLoc, 1, glm::value_ptr(cameraPos));

    // Render the mesh
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);

    // Set vertex attributes
    GLint posAttrib = glGetAttribLocation(shaderProgram, "aPos");
    GLint colorAttrib = glGetAttribLocation(shaderProgram, "aColor");
    GLint normalAttrib = glGetAttribLocation(shaderProgram, "aNormal");

    glEnableVertexAttribArray(posAttrib);
    glVertexAttribPointer(posAttrib, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          (void*)0);

    glEnableVertexAttribArray(colorAttrib);
    glVertexAttribPointer(colorAttrib, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          (void*)offsetof(Vertex, color));

    glEnableVertexAttribArray(normalAttrib);
    glVertexAttribPointer(normalAttrib, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          (void*)offsetof(Vertex, normal));

    glDrawElements(GL_TRIANGLES, indices.size(), GL_UNSIGNED_INT, 0);

    glDisableVertexAttribArray(posAttrib);
    glDisableVertexAttribArray(colorAttrib);
    glDisableVertexAttribArray(normalAttrib);
}

void VoxelRenderer::updateCamera(float deltaTime, const sf::Window& window) {
    float cameraSpeed = 25.0f * deltaTime;  // Adjust speed as needed

    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::W))
        cameraPos += cameraSpeed * cameraFront;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::S))
        cameraPos -= cameraSpeed * cameraFront;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A))
        cameraPos -=
            glm::normalize(glm::cross(cameraFront, cameraUp)) * cameraSpeed;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D))
        cameraPos +=
            glm::normalize(glm::cross(cameraFront, cameraUp)) * cameraSpeed;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Space))
        cameraPos += cameraSpeed * cameraUp;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::LShift))
        cameraPos -= cameraSpeed * cameraUp;
}

void VoxelRenderer::handleMouseMovement(float xoffset, float yoffset) {
    float sensitivity = 0.1f;
    xoffset *= sensitivity;
    yoffset *= sensitivity;

    yaw += xoffset;
    pitch += yoffset;

    // Constrain pitch
    if (pitch > 89.0f) pitch = 89.0f;
    if (pitch < -89.0f) pitch = -89.0f;

    // Update camera front vector
    glm::vec3 front;
    front.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
    front.y = sin(glm::radians(pitch));
    front.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));
    cameraFront = glm::normalize(front);
}

GLuint VoxelRenderer::compileShader(const char* source, GLenum type) {
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, NULL);
    glCompileShader(shader);

    GLint success;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success) {
        char infoLog[512];
        glGetShaderInfoLog(shader, 512, NULL, infoLog);
        std::cerr << "Shader compilation failed: " << infoLog << std::endl;
        return 0;
    }

    return shader;
}

GLuint VoxelRenderer::createShaderProgram() {
    GLuint vertexShader = compileShader(vertexShaderSource, GL_VERTEX_SHADER);
    GLuint fragmentShader =
        compileShader(fragmentShaderSource, GL_FRAGMENT_SHADER);

    if (vertexShader == 0 || fragmentShader == 0) {
        return 0;
    }

    GLuint program = glCreateProgram();
    glAttachShader(program, vertexShader);
    glAttachShader(program, fragmentShader);
    glLinkProgram(program);

    GLint success;
    glGetProgramiv(program, GL_LINK_STATUS, &success);
    if (!success) {
        char infoLog[512];
        glGetProgramInfoLog(program, 512, NULL, infoLog);
        std::cerr << "Shader linking failed: " << infoLog << std::endl;
        return 0;
    }

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    return program;
}

void VoxelRenderer::addCubeFace(const glm::vec3& position,
                                const glm::vec3& normal, const glm::vec3& color,
                                int faceIndex) {
    // Cube vertices for each face (relative to block position)
    glm::vec3 faceVertices[6][4] = {// Front face (z+)
                                    {glm::vec3(0, 0, 1), glm::vec3(1, 0, 1),
                                     glm::vec3(1, 1, 1), glm::vec3(0, 1, 1)},
                                    // Back face (z-)
                                    {glm::vec3(1, 0, 0), glm::vec3(0, 0, 0),
                                     glm::vec3(0, 1, 0), glm::vec3(1, 1, 0)},
                                    // Left face (x-)
                                    {glm::vec3(0, 0, 0), glm::vec3(0, 0, 1),
                                     glm::vec3(0, 1, 1), glm::vec3(0, 1, 0)},
                                    // Right face (x+)
                                    {glm::vec3(1, 0, 1), glm::vec3(1, 0, 0),
                                     glm::vec3(1, 1, 0), glm::vec3(1, 1, 1)},
                                    // Top face (y+)
                                    {glm::vec3(0, 1, 1), glm::vec3(1, 1, 1),
                                     glm::vec3(1, 1, 0), glm::vec3(0, 1, 0)},
                                    // Bottom face (y-)
                                    {glm::vec3(0, 0, 0), glm::vec3(1, 0, 0),
                                     glm::vec3(1, 0, 1), glm::vec3(0, 0, 1)}};

    int face = 0;
    if (normal == glm::vec3(0, 0, -1))
        face = 1;  // back
    else if (normal == glm::vec3(-1, 0, 0))
        face = 2;  // left
    else if (normal == glm::vec3(1, 0, 0))
        face = 3;  // right
    else if (normal == glm::vec3(0, 1, 0))
        face = 4;  // top
    else if (normal == glm::vec3(0, -1, 0))
        face = 5;  // bottom

    // フェイスごとに明暗を調整（より強いコントラスト）
    glm::vec3 faceColor = color;
    switch (face) {
        case 0:
            faceColor *= 1.0f;
            break;  // front - 通常の明るさ
        case 1:
            faceColor *= 0.6f;
            break;  // back - 暗く
        case 2:
            faceColor *= 0.5f;
            break;  // left - かなり暗く
        case 3:
            faceColor *= 0.8f;
            break;  // right - 少し暗く
        case 4:
            faceColor *= 1.2f;
            break;  // top - 明るく（太陽光）
        case 5:
            faceColor *= 0.4f;
            break;  // bottom - 最も暗く
    }

    // 色が1.0を超えないようにクランプ
    faceColor = glm::min(faceColor, glm::vec3(1.0f));

    // Add 4 vertices for this face
    for (int i = 0; i < 4; i++) {
        Vertex vertex;
        vertex.position = position + faceVertices[face][i];
        vertex.color = faceColor;
        vertex.normal = normal;
        vertices.push_back(vertex);
    }

    // Add 2 triangles (6 indices) for this face
    int baseIndex = faceIndex * 4;
    indices.insert(indices.end(), {static_cast<unsigned int>(baseIndex),
                                   static_cast<unsigned int>(baseIndex + 1),
                                   static_cast<unsigned int>(baseIndex + 2),
                                   static_cast<unsigned int>(baseIndex),
                                   static_cast<unsigned int>(baseIndex + 2),
                                   static_cast<unsigned int>(baseIndex + 3)});
}

glm::vec3 VoxelRenderer::getBlockColor(int blockType) {
    switch (blockType) {
        case TerrainGenerator::GRASS:
            return glm::vec3(0.1f, 0.7f, 0.1f);  // 鮮やかな緑
        case TerrainGenerator::DIRT:
            return glm::vec3(0.7f, 0.4f, 0.1f);  // 明るい茶色
        case TerrainGenerator::STONE:
            return glm::vec3(0.4f, 0.4f, 0.4f);  // グレー
        case TerrainGenerator::WATER:
            return glm::vec3(0.1f, 0.3f, 0.9f);  // 鮮やかな青
        case TerrainGenerator::SAND:
            return glm::vec3(1.0f, 0.9f, 0.6f);  // 明るい砂色
        case TerrainGenerator::SNOW:
            return glm::vec3(0.95f, 0.95f, 1.0f);  // 青みがかった白
        default:
            return glm::vec3(1.0f, 0.0f, 1.0f);  // Magenta for unknown
    }
}

bool VoxelRenderer::shouldRenderFace(const TerrainGenerator& terrain, int x,
                                     int y, int z, int face) {
    // Face directions: front, back, left, right, top, bottom
    int dx = 0, dy = 0, dz = 0;

    switch (face) {
        case 0:
            dz = 1;
            break;  // front
        case 1:
            dz = -1;
            break;  // back
        case 2:
            dx = -1;
            break;  // left
        case 3:
            dx = 1;
            break;  // right
        case 4:
            dy = 1;
            break;  // top
        case 5:
            dy = -1;
            break;  // bottom
    }

    int neighborBlock = terrain.getBlock(x + dx, y + dy, z + dz);
    return neighborBlock == TerrainGenerator::AIR ||
           neighborBlock == TerrainGenerator::WATER;
}
