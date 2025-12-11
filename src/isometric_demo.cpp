#include <SFML/Graphics.hpp>
#include <iostream>

#include "isometric_terrain.h"

class IsometricTerrainDemo {
   private:
    sf::RenderWindow window;
    IsometricTerrain terrain;
    sf::Clock deltaClock;


   public:
    IsometricTerrainDemo()
        : window(sf::VideoMode({1200, 800}),
                 "Isometric Terrain - Perlin Noise Generation",
                 sf::Style::Default),
          terrain(&window) {
        window.setFramerateLimit(30);  // パフォーマンス向上のため30FPSに制限
    }

    bool initialize() {
        std::cout << "=== Isometric Terrain Demo ===" << std::endl;
        std::cout << "Recreating the Reddit post style..." << std::endl;

        if (!terrain.initialize()) {
            std::cerr << "Failed to initialize terrain" << std::endl;
            return false;
        }

        std::cout << "Generating terrain with Perlin noise..." << std::endl;
        terrain.generateTerrain();



        return true;
    }

    void run() {
        if (!initialize()) {
            return;
        }

        std::cout << "Controls:" << std::endl;
        std::cout << "  WASD - Move camera" << std::endl;
        std::cout << "  Q/E - Zoom in/out" << std::endl;
        std::cout << "  ESC - Exit" << std::endl;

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

            if (event->is<sf::Event::KeyPressed>()) {
                const auto& keyEvent = event->getIf<sf::Event::KeyPressed>();
                if (keyEvent) {
                    if (keyEvent->code == sf::Keyboard::Key::Escape) {
                        window.close();
                    } else {
                        // 地形制御のキーを処理
                        terrain.handleKeyPress(keyEvent->code);
                    }
                }
            }
        }
    }

    void update(float deltaTime) {
        terrain.handleInput(deltaTime);
    }

    void render() {
        // 黒色の背景
        window.clear(sf::Color::Black);

        terrain.render();

        window.display();
    }
};

int main() {
    IsometricTerrainDemo demo;
    demo.run();

    std::cout << "Isometric terrain demo terminated successfully." << std::endl;
    return 0;
}
