#define GL_SILENCE_DEPRECATION
#include <glad/gl.h>

#include <SFML/Graphics.hpp>
#include <SFML/System.hpp>
#include <SFML/Window.hpp>
#include <cmath>
#include <cstdlib>
#include <iostream>

int main() {
    std::cout << "=== SFML 3.0 Demo ===" << std::endl;

    // SFML ウィンドウを作成（SFML 3.0 APIに対応）
    sf::RenderWindow window(sf::VideoMode({800u, 600u}), "SFML 3.0 Demo");
    window.setVerticalSyncEnabled(true);

    // SFML情報を表示
    std::cout << "SFML version: " << SFML_VERSION_MAJOR << "."
              << SFML_VERSION_MINOR << "." << SFML_VERSION_PATCH << std::endl;

    // SFML形状を作成
    sf::CircleShape circle(50.f);
    circle.setFillColor(sf::Color::Green);
    circle.setPosition({100.f, 100.f});

    sf::RectangleShape rectangle({120.f, 80.f});
    rectangle.setFillColor(sf::Color::Blue);
    rectangle.setPosition({300.f, 200.f});

    // フォントは今回は省略（システムフォントのロードが複雑なため）
    // 代わりに図形のアニメーションに集中

    // メインループ
    sf::Clock clock;
    while (window.isOpen()) {
        // SFML 3.0 APIでのイベント処理
        while (auto event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) {
                window.close();
            }
            if (const auto* keyPressed =
                    event->getIf<sf::Event::KeyPressed>()) {
                if (keyPressed->code == sf::Keyboard::Key::Escape) {
                    window.close();
                }
            }
        }

        // 時間ベースのアニメーション
        float time = clock.getElapsedTime().asSeconds();

        // 円を回転移動
        circle.setPosition(
            {300.f + std::cos(time) * 100.f, 200.f + std::sin(time) * 100.f});

        // 四角形を拡大縮小
        float scale = 1.0f + 0.3f * std::sin(time * 2.0f);
        rectangle.setScale({scale, scale});

        // 背景をクリア
        window.clear(sf::Color(25, 25, 50));  // ダークブルー

        // SFML図形を描画
        window.draw(circle);
        window.draw(rectangle);

        window.display();
    }

    std::cout << "Program terminated successfully." << std::endl;
    return 0;
}
