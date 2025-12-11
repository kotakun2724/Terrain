#define GL_SILENCE_DEPRECATION
#include <glad/gl.h>

#include <SFML/Graphics.hpp>
#include <SFML/Window.hpp>
#include <cmath>
#include <cstdlib>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>

#include "terrain.h"
#include "voxel_renderer.h"

class TerrainDemo {
   private:
    sf::RenderWindow window;
    VoxelRenderer renderer;
    TerrainGenerator terrain;

    // Camera control
    bool firstMouse = true;
    float lastX = 400.0f;
    float lastY = 300.0f;
    sf::Clock deltaClock;

    // Mouse capture
    bool mouseCaptured = false;

   public:
    TerrainDemo()
        : window(sf::VideoMode({1200u, 800u}), "Voxel Terrain Generator",
                 sf::Style::Default),
          terrain(128, 64, 128, 42) {  // 128x64x128 world with seed 42
        window.setVerticalSyncEnabled(true);
        window.setMouseCursorVisible(false);
        mouseCaptured = true;
    }

    bool initialize() {
        // Initialize OpenGL context
        if (!window.setActive(true)) {
            std::cerr << "Failed to activate OpenGL context" << std::endl;
            return false;
        }

        if (!gladLoadGL(
                reinterpret_cast<GLADloadfunc>(sf::Context::getFunction))) {
            std::cerr << "Failed to initialize OpenGL context" << std::endl;
            return false;
        }

        std::cout << "OpenGL version: " << glGetString(GL_VERSION) << std::endl;
        std::cout << "Generating terrain..." << std::endl;

        // Generate terrain
        terrain.generateTerrain();
        std::cout << "Terrain generated!" << std::endl;

        // Initialize renderer
        if (!renderer.initialize()) {
            std::cerr << "Failed to initialize voxel renderer" << std::endl;
            return false;
        }

        std::cout << "Generating mesh..." << std::endl;
        renderer.generateMesh(terrain);
        std::cout << "Mesh generated!" << std::endl;

        // OpenGL settings
        glEnable(GL_DEPTH_TEST);
        glEnable(GL_CULL_FACE);
        glCullFace(GL_BACK);
        glFrontFace(GL_CCW);

        return true;
    }

    void run() {
        if (!initialize()) {
            return;
        }

        std::cout << "=== Voxel Terrain Demo ===" << std::endl;
        std::cout << "Controls:" << std::endl;
        std::cout << "  WASD - Move camera" << std::endl;
        std::cout << "  Mouse - Look around" << std::endl;
        std::cout << "  ESC - Exit" << std::endl;
        std::cout << "  TAB - Toggle mouse capture" << std::endl;

        while (window.isOpen()) {
            float deltaTime = deltaClock.restart().asSeconds();

            handleEvents();
            update(deltaTime);
            render();
        }
    }

   private:
    void handleEvents() {
        while (auto event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) {
                window.close();
            }

            if (const auto* keyPressed =
                    event->getIf<sf::Event::KeyPressed>()) {
                if (keyPressed->code == sf::Keyboard::Key::Escape) {
                    window.close();
                } else if (keyPressed->code == sf::Keyboard::Key::Tab) {
                    mouseCaptured = !mouseCaptured;
                    window.setMouseCursorVisible(!mouseCaptured);
                }
            }

            if (const auto* mouseMoved =
                    event->getIf<sf::Event::MouseMoved>()) {
                if (mouseCaptured) {
                    float xpos = static_cast<float>(mouseMoved->position.x);
                    float ypos = static_cast<float>(mouseMoved->position.y);

                    if (firstMouse) {
                        lastX = xpos;
                        lastY = ypos;
                        firstMouse = false;
                    }

                    float xoffset = xpos - lastX;
                    float yoffset =
                        lastY - ypos;  // Reversed since y-coordinates go from
                                       // bottom to top

                    lastX = xpos;
                    lastY = ypos;

                    renderer.handleMouseMovement(xoffset, yoffset);

                    // Keep mouse centered
                    sf::Vector2i windowCenter(window.getSize().x / 2,
                                              window.getSize().y / 2);
                    sf::Mouse::setPosition(windowCenter, window);
                    lastX = windowCenter.x;
                    lastY = windowCenter.y;
                }
            }
        }
    }

    void update(float deltaTime) { renderer.updateCamera(deltaTime, window); }

    void render() {
        glClearColor(0.53f, 0.81f, 0.92f, 1.0f);  // Sky blue
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        renderer.render();

        window.display();
    }
};

int main() {
    TerrainDemo demo;
    demo.run();

    std::cout << "Terrain demo terminated successfully." << std::endl;
    return 0;
}
