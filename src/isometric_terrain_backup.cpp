#include "isometric_terrain.h"

#include <algorithm>
#include <cmath>
#include <iostream>

IsometricTerrain::IsometricTerrain(sf::RenderWindow* win)
    : window(win),
      terrain(128, 64, 128),
      cameraOffset(600.0f, 300.0f),  // 元サイズ+中央位置調整
      worldOffset(0, 0) {            // ワールドオフセットを初期化

    // 見本画像の正確な色合い（BlockType enumに合わせたインデックス）
    blockColors = {
        sf::Color::Transparent,    // AIR (index 0) - 使用されない
        sf::Color(102, 176, 102),  // GRASS (index 1) - 鮮やかな緑
        sf::Color(100, 181, 255),  // WATER (index 2) - 明るい青
        sf::Color(218, 203, 140),  // SAND (index 3) - 薄い黄土色
        sf::Color(248, 248, 248)   // SNOW (index 4) - 純白に近い
    };

    // 地形生成パラメータを元の地形と同じ値に設定
    terrainParams.noiseScale = 0.03f;  // terrain.cppと同じ
    terrainParams.seaLevelRatio = 4;   // height/4
    terrainParams.continentalWeight = 0.7f;
    terrainParams.mountainWeight = 0.3f;
    terrainParams.detailWeight = 0.1f;
    terrainParams.seed = 0;
}

bool IsometricTerrain::initialize() {
    std::cout << "Initializing isometric terrain renderer..." << std::endl;
    return true;
}

void IsometricTerrain::generateTerrain() {
    std::cout << "Generating terrain with Perlin noise..." << std::endl;
    terrain.generateTerrain();
    needsResort = true;  // 新しい地形のため再ソートが必要
    std::cout << "Terrain generation complete!" << std::endl;
}

void IsometricTerrain::regenerateTerrainWithParams() {
    std::cout << "Regenerating terrain with custom parameters..." << std::endl;
    // 新しいシードで新しい地形ジェネレータを作成
    terrain = TerrainGenerator(128, 64, 128, terrainParams.seed);
    terrain.generateTerrain();
    needsResort = true;
    std::cout << "Terrain regeneration complete!" << std::endl;
}

glm::vec2 IsometricTerrain::worldToIsometric(int x, int y, int z) {
    // アイソメトリック変換公式
    float isoX = (x - z) * (tileWidth * 0.5f);
    float isoY = (x + z) * (tileHeight * 0.5f) - y * tileHeight;

    // ズームとカメラオフセットを適用
    isoX = isoX * zoomLevel + cameraOffset.x;
    isoY = isoY * zoomLevel + cameraOffset.y;

    return glm::vec2(isoX, isoY);
}

sf::Color IsometricTerrain::getBlockColor(TerrainGenerator::BlockType blockType,
                                          bool isTop) {
    if (blockType < 0 || blockType >= blockColors.size()) {
        return sf::Color::Magenta;
    }

    // 草ブロックの特別な処理：上面は緑、側面は茶色
    if (blockType == TerrainGenerator::GRASS) {
        if (isTop) {
            // 上面：鮮やかな緑
            return sf::Color(102, 176, 102);
        } else {
            // 側面：茶色（土の色）
            return sf::Color(139, 90, 43);
        }
    }

    sf::Color baseColor = blockColors[blockType];

    if (isTop) {
        // 他のブロックの上面は明るく
        return sf::Color(std::min(255, static_cast<int>(baseColor.r * 1.15f)),
                         std::min(255, static_cast<int>(baseColor.g * 1.15f)),
                         std::min(255, static_cast<int>(baseColor.b * 1.15f)));
    } else {
        // 他のブロックの側面は暗く
        return sf::Color(static_cast<std::uint8_t>(baseColor.r * 0.75f),
                         static_cast<std::uint8_t>(baseColor.g * 0.75f),
                         static_cast<std::uint8_t>(baseColor.b * 0.75f));
    }
}

void IsometricTerrain::drawBlock(int x, int y, int z,
                                 TerrainGenerator::BlockType blockType) {
    glm::vec2 isoPos = worldToIsometric(x, y, z);

    // 視界外カリング
    float w = tileWidth * zoomLevel;
    float h = tileHeight * zoomLevel;

    if (isoPos.x < -w || isoPos.x > window->getSize().x + w ||
        isoPos.y < -h * 2 || isoPos.y > window->getSize().y + h) {
        return;  // 画面外なので描画をスキップ
    }

    // ブロックの上面（ダイヤモンド形）
    sf::ConvexShape topFace(4);
    topFace.setPoint(0, sf::Vector2f(isoPos.x, isoPos.y));  // 上
    topFace.setPoint(1,
                     sf::Vector2f(isoPos.x + w / 2, isoPos.y + h / 2));  // 右
    topFace.setPoint(2, sf::Vector2f(isoPos.x, isoPos.y + h));           // 下
    topFace.setPoint(3,
                     sf::Vector2f(isoPos.x - w / 2, isoPos.y + h / 2));  // 左
    topFace.setFillColor(getBlockColor(blockType, true));

    // ブロックの左側面
    sf::ConvexShape leftFace(4);
    leftFace.setPoint(
        0, sf::Vector2f(isoPos.x - w / 2, isoPos.y + h / 2));        // 左上
    leftFace.setPoint(1, sf::Vector2f(isoPos.x, isoPos.y + h));      // 右上
    leftFace.setPoint(2, sf::Vector2f(isoPos.x, isoPos.y + h + h));  // 右下
    leftFace.setPoint(
        3, sf::Vector2f(isoPos.x - w / 2, isoPos.y + h / 2 + h));  // 左下
    leftFace.setFillColor(getBlockColor(blockType, false));

    // ブロックの右側面
    sf::ConvexShape rightFace(4);
    rightFace.setPoint(0, sf::Vector2f(isoPos.x, isoPos.y + h));  // 左上
    rightFace.setPoint(
        1, sf::Vector2f(isoPos.x + w / 2, isoPos.y + h / 2));  // 右上
    rightFace.setPoint(
        2, sf::Vector2f(isoPos.x + w / 2, isoPos.y + h / 2 + h));     // 右下
    rightFace.setPoint(3, sf::Vector2f(isoPos.x, isoPos.y + h + h));  // 左下
    rightFace.setFillColor(getBlockColor(blockType, false));

    // 描画順序：左面 → 右面 → 上面
    window->draw(leftFace);
    window->draw(rightFace);
    window->draw(topFace);
}

std::vector<IsometricTerrain::BlockInfo> IsometricTerrain::getSortedBlocks() {
    if (!needsResort && !cachedBlocks.empty()) {
        return cachedBlocks;
    }

    cachedBlocks.clear();

    // 描画範囲を固定（0-127）にして、ワールドオフセットを適用
    int renderSize = 128;  // 描画するブロック数

    std::cout << "Rendering with world offset: (" << worldOffset.x << ", "
              << worldOffset.y << ")" << std::endl;

    // 描画範囲内のすべてのブロックを処理
    for (int x = 0; x < renderSize; x++) {
        for (int z = 0; z < renderSize; z++) {
            // ワールド座標を計算
            int worldX = x + worldOffset.x;
            int worldZ = z + worldOffset.y;

            // 地表から上のすべての非空気ブロックを表示
            for (int y = 0; y < terrain.getHeight(); y++) {
                int blockType = getBlockAtWorld(worldX, y, worldZ);
                if (blockType != TerrainGenerator::AIR) {
                    BlockInfo info;
                    // ローカル座標（描画用）- 常に0-127の範囲
                    info.x = x;
                    info.y = y;
                    info.z = z;
                    info.type =
                        static_cast<TerrainGenerator::BlockType>(blockType);
                    // より詳細な深度計算
                    info.depth = (info.x + info.z) * 100.0f + y;
                    cachedBlocks.push_back(info);
                }
            }
        }
    }

    // 深度ソート（遠いものから近いものへ）
    std::sort(cachedBlocks.begin(), cachedBlocks.end(),
              [](const BlockInfo& a, const BlockInfo& b) {
                  return a.depth < b.depth;
              });

    needsResort = false;
    return cachedBlocks;
}

void IsometricTerrain::render() {
    auto blocks = getSortedBlocks();

    // 深度順に描画
    for (const auto& block : blocks) {
        drawBlock(block.x, block.y, block.z, block.type);
    }
}

void IsometricTerrain::handleInput(float deltaTime) {
    const float moveInterval = 0.2f;  // 移動間隔（秒）
    bool moved = false;

    // WASD でワールドを移動（地形をスクロール）
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::W)) {
        moveTimers[0] += deltaTime;
        if (moveTimers[0] >= moveInterval) {
            moveWorld(0, -1);  // Z軸負方向（上方向）
            moveTimers[0] = 0.0f;
            moved = true;
        }
    } else {
        moveTimers[0] = 0.0f;
    }

    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::S)) {
        moveTimers[1] += deltaTime;
        if (moveTimers[1] >= moveInterval) {
            moveWorld(0, 1);  // Z軸正方向（下方向）
            moveTimers[1] = 0.0f;
            moved = true;
        }
    } else {
        moveTimers[1] = 0.0f;
    }

    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A)) {
        moveTimers[2] += deltaTime;
        if (moveTimers[2] >= moveInterval) {
            moveWorld(-1, 0);  // X軸負方向（左方向）
            moveTimers[2] = 0.0f;
            moved = true;
        }
    } else {
        moveTimers[2] = 0.0f;
    }

    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D)) {
        moveTimers[3] += deltaTime;
        if (moveTimers[3] >= moveInterval) {
            moveWorld(1, 0);  // X軸正方向（右方向）
            moveTimers[3] = 0.0f;
            moved = true;
        }
    } else {
        moveTimers[3] = 0.0f;
    }

    // Q/E でズーム
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Q)) {
        float oldZoom = zoomLevel;
        zoomLevel = std::max(0.1f, zoomLevel - deltaTime);
        if (oldZoom != zoomLevel) moved = true;
    }
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::E)) {
        float oldZoom = zoomLevel;
        zoomLevel = std::min(3.0f, zoomLevel + deltaTime);
        if (oldZoom != zoomLevel) moved = true;
    }

    if (moved) {
        needsResort = true;
    }
}

void IsometricTerrain::handleKeyPress(sf::Keyboard::Key key) {
    switch (key) {
        case sf::Keyboard::Key::R:
            // 地形再生成
            terrainParams.seed = static_cast<unsigned int>(std::time(nullptr));
            regenerateTerrainWithParams();
            break;
        case sf::Keyboard::Key::Num1:
            // ノイズスケールを下げる（より大きな地形）
            terrainParams.noiseScale =
                std::max(0.01f, terrainParams.noiseScale - 0.01f);
            break;
        case sf::Keyboard::Key::Num2:
            // ノイズスケールを上げる（より細かい地形）
            terrainParams.noiseScale =
                std::min(0.2f, terrainParams.noiseScale + 0.01f);
            break;
        case sf::Keyboard::Key::Num3:
            // 海面レベルを下げる
            terrainParams.seaLevelRatio =
                std::min(8, terrainParams.seaLevelRatio + 1);
            break;
        case sf::Keyboard::Key::Num4:
            // 海面レベルを上げる
            terrainParams.seaLevelRatio =
                std::max(2, terrainParams.seaLevelRatio - 1);
            break;
        default:
            break;
    }
}


    sf::RectangleShape titleDot(sf::Vector2f(4, 4));
    titleDot.setFillColor(sf::Color::White);
    for (int i = 0; i < 8; i++) {
        titleDot.setPosition(sf::Vector2f(20 + i * 8, 22));
        window->draw(titleDot);
    }

    float yPos = 55;
    float xPos = 25;

    // コントロール説明をより直感的に表示
    struct ControlInfo {
        sf::Color keyColor;
        sf::Color valueColor;
        std::string description;
        bool hasValue;
        float currentValue;
        float minValue;
        float maxValue;
    };

    ControlInfo controls[] = {
        {sf::Color(220, 20, 60), sf::Color::White, "R - Regenerate Terrain",
         false, 0, 0, 0},
        {sf::Color(32, 178, 170), sf::Color::White, "H - Toggle UI", false, 0,
         0, 0},
        {sf::Color(255, 215, 0), sf::Color(255, 215, 0), "WASD - Move Terrain",
         false, 0, 0, 0},
        {sf::Color(50, 205, 50), sf::Color(50, 205, 50), "Q/E - Zoom", true,
         zoomLevel, 0.1f, 3.0f},
        {sf::Color(100, 149, 237), sf::Color(100, 149, 237),
         "1/2 - Noise Scale", true, terrainParams.noiseScale, 0.01f, 0.2f},
        {sf::Color(30, 144, 255), sf::Color(30, 144, 255), "3/4 - Sea Level",
         true, (float)terrainParams.seaLevelRatio, 2.0f, 8.0f}};

    for (int i = 0; i < 6; i++) {
        // キーのボックス表示
        sf::RectangleShape keyBox(sf::Vector2f(12, 12));
        keyBox.setPosition(sf::Vector2f(xPos, yPos + i * 30));
        keyBox.setFillColor(controls[i].keyColor);
        keyBox.setOutlineColor(sf::Color::White);
        keyBox.setOutlineThickness(1);
        window->draw(keyBox);

        // 説明ラベルを点で表現
        for (int j = 0; j < (int)controls[i].description.length() && j < 25;
             j++) {
            sf::CircleShape labelDot(1.5f);
            labelDot.setPosition(
                sf::Vector2f(xPos + 20 + j * 3, yPos + i * 30 + 4));
            labelDot.setFillColor(sf::Color(200, 200, 200));
            window->draw(labelDot);
        }

        // 値がある場合はプログレスバーを表示
        if (controls[i].hasValue) {
            // バー背景
            sf::RectangleShape barBg(sf::Vector2f(120, 8));
            barBg.setPosition(sf::Vector2f(xPos + 250, yPos + i * 30 + 2));
            barBg.setFillColor(sf::Color(50, 50, 50));
            barBg.setOutlineColor(sf::Color(100, 100, 100));
            barBg.setOutlineThickness(1);
            window->draw(barBg);

            // 現在値バー
            float ratio = (controls[i].currentValue - controls[i].minValue) /
                          (controls[i].maxValue - controls[i].minValue);
            ratio = std::max(0.0f, std::min(1.0f, ratio));

            sf::RectangleShape valueBar(sf::Vector2f(118 * ratio, 6));
            valueBar.setPosition(sf::Vector2f(xPos + 251, yPos + i * 30 + 3));
            valueBar.setFillColor(controls[i].valueColor);
            window->draw(valueBar);

            // 数値を点のパターンで表現
            int numDots = (int)(ratio * 10);
            for (int d = 0; d < numDots; d++) {
                sf::CircleShape valueDot(2);
                valueDot.setPosition(
                    sf::Vector2f(xPos + 255 + d * 11, yPos + i * 30 + 15));
                valueDot.setFillColor(controls[i].valueColor);
                window->draw(valueDot);
            }
        }
    }

    // ワールド座標表示
    yPos += 200;
    sf::RectangleShape coordPanel(sf::Vector2f(360, 40));
    coordPanel.setPosition(sf::Vector2f(25, yPos));
    coordPanel.setFillColor(sf::Color(40, 45, 55, 200));
    coordPanel.setOutlineColor(sf::Color(70, 130, 180));
    coordPanel.setOutlineThickness(1);
    window->draw(coordPanel);

    // 座標ラベル
    sf::CircleShape coordDot(2);
    coordDot.setFillColor(sf::Color::Yellow);
    for (int i = 0; i < 8; i++) {  // "WORLD XY"
        coordDot.setPosition(sf::Vector2f(35 + i * 6, yPos + 8));
        window->draw(coordDot);
    }

    // X座標表示
    int displayX = std::abs(worldOffset.x) % 100;
    for (int i = 0; i < displayX / 10; i++) {
        sf::RectangleShape xBar(sf::Vector2f(4, 12));
        xBar.setPosition(sf::Vector2f(100 + i * 6, yPos + 5));
        xBar.setFillColor(sf::Color(255, 100, 100));
        window->draw(xBar);
    }

    // Y座標表示
    int displayZ = std::abs(worldOffset.y) % 100;
    for (int i = 0; i < displayZ / 10; i++) {
        sf::RectangleShape zBar(sf::Vector2f(4, 12));
        zBar.setPosition(sf::Vector2f(220 + i * 6, yPos + 5));
        zBar.setFillColor(sf::Color(100, 255, 100));
        window->draw(zBar);
    }

    // シード値をより美しいパターンで表現
    yPos += 45;
    sf::RectangleShape seedPanel(sf::Vector2f(360, 20));
    seedPanel.setPosition(sf::Vector2f(25, yPos));
    seedPanel.setFillColor(sf::Color(60, 40, 80, 200));
    seedPanel.setOutlineColor(sf::Color(120, 80, 160));
    seedPanel.setOutlineThickness(1);
    window->draw(seedPanel);

    // シード値を幾何学パターンで表現
    unsigned int seed = terrainParams.seed;
    for (int i = 0; i < 12; i++) {
        int pattern = (seed >> (i * 2)) & 0x3;
        sf::Color patternColor;

        switch (pattern) {
            case 0:
                patternColor = sf::Color(255, 100, 150);
                break;
            case 1:
                patternColor = sf::Color(100, 255, 150);
                break;
            case 2:
                patternColor = sf::Color(150, 150, 255);
                break;
            default:
                patternColor = sf::Color(255, 255, 100);
                break;
        }

        if (pattern == 0 || pattern == 2) {
            // 四角形
            sf::RectangleShape patternShape(sf::Vector2f(6, 6));
            patternShape.setPosition(sf::Vector2f(35 + i * 25, yPos + 7));
            patternShape.setFillColor(patternColor);
            window->draw(patternShape);
        } else {
            // 円形
            sf::CircleShape patternCircle(3);
            patternCircle.setPosition(sf::Vector2f(35 + i * 25, yPos + 7));
            patternCircle.setFillColor(patternColor);
            window->draw(patternCircle);
        }
    }

    // 右下にヘルプメッセージ
    if (!showUI) {
        sf::RectangleShape helpBox(sf::Vector2f(120, 25));
        helpBox.setPosition(
            sf::Vector2f(window->getSize().x - 130, window->getSize().y - 35));
        helpBox.setFillColor(sf::Color(0, 0, 0, 180));
        helpBox.setOutlineColor(sf::Color::White);
        helpBox.setOutlineThickness(1);
        window->draw(helpBox);

        // "Press H for Help" を図形で表現
        sf::CircleShape helpDot(2);
        helpDot.setFillColor(sf::Color::White);
        for (int i = 0; i < 12; i++) {
            helpDot.setPosition(sf::Vector2f(window->getSize().x - 125 + i * 8,
                                             window->getSize().y - 22));
            window->draw(helpDot);
        }
    }
}

// ワールド座標からブロックを取得（Perlin Noiseで動的生成）
int IsometricTerrain::getBlockAtWorld(int worldX, int worldY, int worldZ) {
    // 範囲チェック
    if (worldY < 0 || worldY >= terrain.getHeight()) {
        return TerrainGenerator::AIR;
    }

    // 元の地形の範囲（0-127）
    // worldOffsetが(0,0)の時、worldX=0-127が元の地形に対応
    // つまり、worldX が 0-127 の範囲内であれば元の地形データを使用
    if (worldX >= 0 && worldX < terrain.getWidth() && worldZ >= 0 &&
        worldZ < terrain.getDepth()) {
        return terrain.getBlock(worldX, worldY, worldZ);
    }

    // デバッグ用：範囲外の座標を確認
    static int debugCount = 0;
    if (debugCount < 10 && worldY == 20) {  // 高度20でのみログ出力
        std::cout << "Generating dynamic block at world (" << worldX << ", "
                  << worldY << ", " << worldZ << ")" << std::endl;
        debugCount++;
    }

    // 範囲外の場合はPerlin Noiseで動的生成（元の地形と完全に同じパラメータ）
    PerlinNoise perlin(terrainParams.seed);
    const double scale = terrainParams.noiseScale;
    const int seaLevel = terrain.getHeight() / terrainParams.seaLevelRatio;

    // terrain.cppと完全に同じ生成ロジック
    double continentalNoise = perlin.octaveNoise(
        worldX * scale * 0.3, worldZ * scale * 0.3, 0, 2, 0.8);
    double mountainNoise = perlin.octaveNoise(worldX * scale * 0.8,
                                              worldZ * scale * 0.8, 0, 3, 0.6);
    double detailNoise = perlin.octaveNoise(worldX * scale * 2.0,
                                            worldZ * scale * 2.0, 0, 2, 0.2);

    // なだらかで大きな地形特徴
    double combinedHeight = (continentalNoise + 0.2) * 0.7 +
                            mountainNoise * 0.3 + detailNoise * 0.1;
    int surfaceHeight =
        seaLevel + (int)(combinedHeight * (terrain.getHeight() / 2.5));
    surfaceHeight =
        std::max(0, std::min(terrain.getHeight() - 1, surfaceHeight));

    // ブロックタイプを決定
    if (worldY > surfaceHeight) {
        if (worldY <= seaLevel) {
            return TerrainGenerator::WATER;
        }
        return TerrainGenerator::AIR;
    } else if (worldY == surfaceHeight) {
        if (surfaceHeight <= seaLevel) {
            return TerrainGenerator::SAND;
        } else if (surfaceHeight <= seaLevel + 2) {
            return TerrainGenerator::SAND;
        } else if (surfaceHeight <= seaLevel + 25) {
            return TerrainGenerator::GRASS;
        } else {
            return TerrainGenerator::SNOW;
        }
    } else {
        return TerrainGenerator::GRASS;  // 地下
    }
}

// ワールドをスクロール
void IsometricTerrain::moveWorld(int dx, int dz) {
    worldOffset.x += dx;
    worldOffset.y += dz;
    needsResort = true;

    std::cout << "World offset: (" << worldOffset.x << ", " << worldOffset.y
              << ")" << std::endl;
}
