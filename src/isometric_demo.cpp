#include <SFML/Graphics.hpp>
#include <iomanip>
#include <iostream>
#include <sstream>

#include "isometric_terrain.h"
#include "performance_profiler.h"

class IsometricTerrainDemo {
   private:
    sf::RenderWindow window;
    IsometricTerrain terrain;
    sf::Clock deltaClock;
    PerformanceProfiler profiler;
    sf::Font font;
    bool fontLoaded = false;


   public:
    IsometricTerrainDemo()
        : window(sf::VideoMode({1200, 800}),
                 "Isometric Terrain - Performance Optimized",
                 sf::Style::Default),
          terrain(&window) {
        // FPS制限を解除して実際のパフォーマンスを測定
        // window.setFramerateLimit(30);
        terrain.setProfiler(&profiler);
        
        // フォントの読み込み（システムフォントを試す）
        // macOSの場合、デフォルトフォントを使用
        #ifdef __APPLE__
        // macOSではシステムフォントを使用できないため、フォントなしで表示
        fontLoaded = false;
        #else
        // 他のプラットフォームではフォントを試す
        fontLoaded = font.loadFromFile("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf");
        #endif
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
        std::cout << "  R - Regenerate terrain" << std::endl;
        std::cout << "  ESC - Exit" << std::endl;
        std::cout << "\nPerformance monitoring enabled." << std::endl;

        while (window.isOpen()) {
            profiler.startFrame();
            float deltaTime = deltaClock.restart().asSeconds();

            handleEvents();
            update(deltaTime);
            render();
            profiler.endFrame();
            
            // パフォーマンス情報をコンソールに出力（1秒ごと）
            static double lastPrintTime = 0.0;
            static sf::Clock printClock;
            if (printClock.getElapsedTime().asSeconds() - lastPrintTime >= 1.0) {
                std::cout << "FPS: " << static_cast<int>(profiler.getFPS()) 
                          << " | Frame Time: " << profiler.getFrameTime() << " ms" << std::endl;
                lastPrintTime = printClock.getElapsedTime().asSeconds();
            }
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

        // パフォーマンス情報を画面に表示
        renderPerformanceInfo();

        window.display();
    }

    void renderPerformanceInfo() {
        if (!fontLoaded) {
            // フォントがない場合は簡易的なテキスト表示（矩形で囲む）
            // 実際のテキスト表示にはフォントが必要なので、ここではスキップ
            return;
        }

        std::stringstream ss;
        ss << "FPS: " << static_cast<int>(profiler.getFPS()) << "\n";
        ss << "Frame Time: " << std::fixed << std::setprecision(2) 
           << profiler.getFrameTime() << " ms\n\n";

        const auto& profiles = profiler.getProfiles();
        for (const auto& profile : profiles) {
            if (profile.callCount > 0) {
                double avgTime = profile.totalTime / profile.callCount;
                ss << profile.name << ":\n";
                ss << "  Avg: " << std::fixed << std::setprecision(2) << avgTime << " ms\n";
                ss << "  Last: " << std::fixed << std::setprecision(2) << profile.lastTime << " ms\n";
            }
        }

        sf::Text text(font, ss.str(), 14);
        text.setFillColor(sf::Color::White);
        text.setPosition(sf::Vector2f(10.0f, 10.0f));

        // 背景を半透明の黒で描画
        sf::RectangleShape background;
        background.setFillColor(sf::Color(0, 0, 0, 180));
        sf::FloatRect textBounds = text.getLocalBounds();
        background.setSize(sf::Vector2f(textBounds.size.x + 20.0f, textBounds.size.y + 20.0f));
        background.setPosition(sf::Vector2f(5.0f, 5.0f));

        window.draw(background);
        window.draw(text);
    }
};

int main() {
    IsometricTerrainDemo demo;
    demo.run();

    std::cout << "Isometric terrain demo terminated successfully." << std::endl;
    return 0;
}
