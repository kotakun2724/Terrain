#pragma once
#include <SFML/Graphics.hpp>
#include <glm/glm.hpp>
#include <vector>

#include "terrain.h"

class IsometricTerrain {
   private:
    sf::RenderWindow* window;
    TerrainGenerator terrain;

    // アイソメトリック変換パラメータ（見本画像と同じ比率）
    float tileWidth = 12.0f;  // 見本画像の小さなブロック
    float tileHeight = 6.0f;

    // カメラ設定
    glm::vec2 cameraOffset;
    float zoomLevel = 1.5f;  // 初期ズームを調整

    // 無限地形スクロール用
    glm::ivec2 worldOffset;                          // ワールド座標のオフセット
    float moveTimers[4] = {0.0f, 0.0f, 0.0f, 0.0f};  // W,S,A,D用タイマー

    // ブロックの色
    std::vector<sf::Color> blockColors;

    // 深度ソート用の構造体
    struct BlockInfo {
        int x, y, z;
        TerrainGenerator::BlockType type;
        float depth;
    };

    // パフォーマンス最適化
    std::vector<BlockInfo> cachedBlocks;
    bool needsResort = true;



    // 地形生成パラメータ
    struct TerrainParams {
        float noiseScale = 0.08f;
        int seaLevelRatio = 4;  // height / seaLevelRatio
        float continentalWeight = 0.6f;
        float mountainWeight = 0.4f;
        float detailWeight = 0.2f;
        unsigned int seed = 0;
    } terrainParams;

   public:
    IsometricTerrain(sf::RenderWindow* win);
    ~IsometricTerrain() = default;

    bool initialize();
    void generateTerrain();
    void render();
    void handleInput(float deltaTime);
    void handleKeyPress(sf::Keyboard::Key key);
    void setCameraOffset(const glm::vec2& offset) {
        cameraOffset = offset;
        needsResort = true;
    }

   private:
    // アイソメトリック座標変換
    glm::vec2 worldToIsometric(int x, int y, int z);

    // ブロック描画
    void drawBlock(int x, int y, int z, TerrainGenerator::BlockType blockType);

    // 色の取得
    sf::Color getBlockColor(TerrainGenerator::BlockType blockType,
                            bool isTop = false);

    std::vector<BlockInfo> getSortedBlocks();

    // 地形再生成
    void regenerateTerrainWithParams();

    // 無限地形用
    int getBlockAtWorld(int worldX, int worldY, int worldZ);
    void moveWorld(int dx, int dz);
};
