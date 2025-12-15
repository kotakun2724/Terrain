#include "isometric_terrain.h"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <unordered_map>

IsometricTerrain::IsometricTerrain(sf::RenderWindow* win)
    : window(win),
      terrain(128, 64, 128),
      cameraOffset(600.0f, 300.0f),  // 元サイズ+中央位置調整
      worldOffset(0, 0),            // ワールドオフセットを初期化
      cachedPerlinNoise(nullptr),
      cachedPerlinSeed(0xFFFFFFFF) {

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
    
    // 描画オブジェクトの初期化
    topFaceShape.setPointCount(4);
    leftFaceShape.setPointCount(4);
    rightFaceShape.setPointCount(4);
    shapesInitialized = true;
    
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

    // 視界外カリング（最適化：早期リターン）
    float w = tileWidth * zoomLevel;
    float h = tileHeight * zoomLevel;
    float margin = w * 2.0f;  // マージンを大きくして、より積極的にカリング

    if (isoPos.x < -margin || isoPos.x > window->getSize().x + margin ||
        isoPos.y < -margin * 2 || isoPos.y > window->getSize().y + margin * 2) {
        return;  // 画面外なので描画をスキップ
    }

    // 描画オブジェクトの再利用（メモリ割り当てを削減）
    if (shapesInitialized) {
        // 上面（ダイヤモンド形）
        topFaceShape.setPoint(0, sf::Vector2f(isoPos.x, isoPos.y));  // 上
        topFaceShape.setPoint(1, sf::Vector2f(isoPos.x + w / 2, isoPos.y + h / 2));  // 右
        topFaceShape.setPoint(2, sf::Vector2f(isoPos.x, isoPos.y + h));  // 下
        topFaceShape.setPoint(3, sf::Vector2f(isoPos.x - w / 2, isoPos.y + h / 2));  // 左
        topFaceShape.setFillColor(getBlockColor(blockType, true));

        // 左側面
        leftFaceShape.setPoint(0, sf::Vector2f(isoPos.x - w / 2, isoPos.y + h / 2));  // 左上
        leftFaceShape.setPoint(1, sf::Vector2f(isoPos.x, isoPos.y + h));  // 右上
        leftFaceShape.setPoint(2, sf::Vector2f(isoPos.x, isoPos.y + h + h));  // 右下
        leftFaceShape.setPoint(3, sf::Vector2f(isoPos.x - w / 2, isoPos.y + h / 2 + h));  // 左下
        leftFaceShape.setFillColor(getBlockColor(blockType, false));

        // 右側面
        rightFaceShape.setPoint(0, sf::Vector2f(isoPos.x, isoPos.y + h));  // 左上
        rightFaceShape.setPoint(1, sf::Vector2f(isoPos.x + w / 2, isoPos.y + h / 2));  // 右上
        rightFaceShape.setPoint(2, sf::Vector2f(isoPos.x + w / 2, isoPos.y + h / 2 + h));  // 右下
        rightFaceShape.setPoint(3, sf::Vector2f(isoPos.x, isoPos.y + h + h));  // 左下
        rightFaceShape.setFillColor(getBlockColor(blockType, false));

        // 描画順序：左面 → 右面 → 上面
        window->draw(leftFaceShape);
        window->draw(rightFaceShape);
        window->draw(topFaceShape);
    } else {
        // フォールバック（初期化前）
        sf::ConvexShape topFace(4);
        topFace.setPoint(0, sf::Vector2f(isoPos.x, isoPos.y));
        topFace.setPoint(1, sf::Vector2f(isoPos.x + w / 2, isoPos.y + h / 2));
        topFace.setPoint(2, sf::Vector2f(isoPos.x, isoPos.y + h));
        topFace.setPoint(3, sf::Vector2f(isoPos.x - w / 2, isoPos.y + h / 2));
        topFace.setFillColor(getBlockColor(blockType, true));

        sf::ConvexShape leftFace(4);
        leftFace.setPoint(0, sf::Vector2f(isoPos.x - w / 2, isoPos.y + h / 2));
        leftFace.setPoint(1, sf::Vector2f(isoPos.x, isoPos.y + h));
        leftFace.setPoint(2, sf::Vector2f(isoPos.x, isoPos.y + h + h));
        leftFace.setPoint(3, sf::Vector2f(isoPos.x - w / 2, isoPos.y + h / 2 + h));
        leftFace.setFillColor(getBlockColor(blockType, false));

        sf::ConvexShape rightFace(4);
        rightFace.setPoint(0, sf::Vector2f(isoPos.x, isoPos.y + h));
        rightFace.setPoint(1, sf::Vector2f(isoPos.x + w / 2, isoPos.y + h / 2));
        rightFace.setPoint(2, sf::Vector2f(isoPos.x + w / 2, isoPos.y + h / 2 + h));
        rightFace.setPoint(3, sf::Vector2f(isoPos.x, isoPos.y + h + h));
        rightFace.setFillColor(getBlockColor(blockType, false));

        window->draw(leftFace);
        window->draw(rightFace);
        window->draw(topFace);
    }
}

std::vector<IsometricTerrain::BlockInfo> IsometricTerrain::getSortedBlocks() {
    if (profiler) profiler->startProfile("getSortedBlocks");
    
    if (!needsResort && !cachedBlocks.empty()) {
        if (profiler) profiler->endProfile();
        return cachedBlocks;
    }

    cachedBlocks.clear();
    cachedBlocks.reserve(16384);  // より大きな予約でメモリ再確保を削減

    // 描画範囲を固定（0-127）にして、ワールドオフセットを適用
    int renderSize = 128;  // 描画するブロック数
    
    // 視界カリング：画面に表示される範囲のみ処理（最適化：より正確な範囲計算）
    float tileW = tileWidth * zoomLevel;
    float tileH = tileHeight * zoomLevel;
    int margin = 16;  // マージンを調整
    
    int startX = std::max(0, static_cast<int>((-cameraOffset.x - margin * tileW) / tileW));
    int endX = std::min(renderSize, static_cast<int>((window->getSize().x - cameraOffset.x + margin * tileW) / tileW));
    int startZ = std::max(0, static_cast<int>((-cameraOffset.y - margin * tileH) / tileH));
    int endZ = std::min(renderSize, static_cast<int>((window->getSize().y - cameraOffset.y + margin * tileH) / tileH));

    // 描画範囲内のすべてのブロックを処理
    for (int x = startX; x < endX; x++) {
        for (int z = startZ; z < endZ; z++) {
            // ワールド座標を計算
            int worldX = x + worldOffset.x;
            int worldZ = z + worldOffset.y;

            // 表面検出による最適化：上から下に検索して表面ブロックのみ描画
            bool foundSurface = false;
            int surfaceDepth = 0;
            for (int y = terrain.getHeight() - 1; y >= 0; y--) {
                int blockType = getBlockAtWorld(worldX, y, worldZ);
                if (blockType != TerrainGenerator::AIR) {
                    if (!foundSurface) {
                        foundSurface = true;
                        surfaceDepth = 0;
                    }
                    
                    // 表面から一定深度まで（水面下も含む）描画
                    if (surfaceDepth < 8) {  // 表面から8ブロック下まで
                        BlockInfo info;
                        info.x = x;
                        info.y = y;
                        info.z = z;
                        info.type = static_cast<TerrainGenerator::BlockType>(blockType);
                        info.depth = (info.x + info.z) * 100.0f + y;
                        cachedBlocks.push_back(info);
                        surfaceDepth++;
                    } else {
                        break;  // 深すぎるので打ち切り
                    }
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
    
    if (profiler) profiler->endProfile();
    return cachedBlocks;
}

void IsometricTerrain::render() {
    if (profiler) profiler->startProfile("render");
    
    auto blocks = getSortedBlocks();

    if (profiler) profiler->startProfile("drawBlocks");
    // 深度順に描画
    for (const auto& block : blocks) {
        drawBlock(block.x, block.y, block.z, block.type);
    }
    if (profiler) profiler->endProfile();
    
    if (profiler) profiler->endProfile();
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
        default:
            break;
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

    // キャッシュチェック（範囲外ブロックの生成結果をキャッシュ）
    BlockCacheKey cacheKey{worldX, worldY, worldZ};
    auto cacheIt = blockCache.find(cacheKey);
    if (cacheIt != blockCache.end()) {
        return cacheIt->second;
    }

    // 範囲外の場合はPerlin Noiseで動的生成（元の地形と完全に同じパラメータ）
    // パフォーマンス最適化：PerlinNoiseオブジェクトを再利用
    if (!cachedPerlinNoise || cachedPerlinSeed != terrainParams.seed) {
        if (cachedPerlinNoise) {
            delete cachedPerlinNoise;
        }
        cachedPerlinNoise = new PerlinNoise(terrainParams.seed);
        cachedPerlinSeed = terrainParams.seed;
    }
    
    const double scale = terrainParams.noiseScale;
    const int seaLevel = terrain.getHeight() / terrainParams.seaLevelRatio;

    // terrain.cppと完全に同じ生成ロジック
    double continentalNoise = cachedPerlinNoise->octaveNoise(
        worldX * scale * 0.3, worldZ * scale * 0.3, 0, 2, 0.8);
    double mountainNoise = cachedPerlinNoise->octaveNoise(worldX * scale * 0.8,
                                              worldZ * scale * 0.8, 0, 3, 0.6);
    double detailNoise = cachedPerlinNoise->octaveNoise(worldX * scale * 2.0,
                                            worldZ * scale * 2.0, 0, 2, 0.2);

    // なだらかで大きな地形特徴
    double combinedHeight = (continentalNoise + 0.2) * 0.7 +
                            mountainNoise * 0.3 + detailNoise * 0.1;
    int surfaceHeight =
        seaLevel + (int)(combinedHeight * (terrain.getHeight() / 2.5));
    surfaceHeight =
        std::max(0, std::min(terrain.getHeight() - 1, surfaceHeight));

    // ブロックタイプを決定
    int blockType;
    if (worldY > surfaceHeight) {
        if (worldY <= seaLevel) {
            blockType = TerrainGenerator::WATER;
        } else {
            blockType = TerrainGenerator::AIR;
        }
    } else if (worldY == surfaceHeight) {
        if (surfaceHeight <= seaLevel) {
            blockType = TerrainGenerator::SAND;
        } else if (surfaceHeight <= seaLevel + 2) {
            blockType = TerrainGenerator::SAND;
        } else if (surfaceHeight <= seaLevel + 25) {
            blockType = TerrainGenerator::GRASS;
        } else {
            blockType = TerrainGenerator::SNOW;
        }
    } else {
        blockType = TerrainGenerator::GRASS;  // 地下
    }

    // キャッシュに保存（サイズ制限あり）
    if (blockCache.size() < CACHE_SIZE_LIMIT) {
        blockCache[cacheKey] = blockType;
    } else {
        // キャッシュが満杯の場合は古いエントリを削除（簡易版：最初の1/4を削除）
        auto it = blockCache.begin();
        for (size_t i = 0; i < CACHE_SIZE_LIMIT / 4 && it != blockCache.end(); ++i) {
            it = blockCache.erase(it);
        }
        blockCache[cacheKey] = blockType;
    }

    return blockType;
}

// ワールドをスクロール
void IsometricTerrain::moveWorld(int dx, int dz) {
    worldOffset.x += dx;
    worldOffset.y += dz;
    needsResort = true;
}

