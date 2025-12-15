#pragma once
#include <SFML/Graphics.hpp>
#include <glm/glm.hpp>
#include <unordered_map>
#include <vector>

#include "performance_profiler.h"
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

    // Perlin Noise計算のキャッシュ（範囲外ブロック生成用）
    struct BlockCacheKey {
        int x, y, z;
        bool operator==(const BlockCacheKey& other) const {
            return x == other.x && y == other.y && z == other.z;
        }
    };
    struct BlockCacheKeyHash {
        std::size_t operator()(const BlockCacheKey& k) const {
            return std::hash<int>()(k.x) ^ (std::hash<int>()(k.y) << 1) ^
                   (std::hash<int>()(k.z) << 2);
        }
    };
    std::unordered_map<BlockCacheKey, int, BlockCacheKeyHash> blockCache;
    static constexpr int CACHE_SIZE_LIMIT = 10000;  // キャッシュサイズ制限

    // Perlin Noiseオブジェクトの再利用（メモリリークを防ぐ）
    PerlinNoise* cachedPerlinNoise = nullptr;
    unsigned int cachedPerlinSeed = 0xFFFFFFFF;

    // 描画オブジェクトの再利用
    sf::ConvexShape topFaceShape;
    sf::ConvexShape leftFaceShape;
    sf::ConvexShape rightFaceShape;
    bool shapesInitialized = false;

    // パフォーマンス測定
    PerformanceProfiler* profiler = nullptr;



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
    ~IsometricTerrain() {
        if (cachedPerlinNoise) {
            delete cachedPerlinNoise;
            cachedPerlinNoise = nullptr;
        }
    }

    bool initialize();
    void generateTerrain();
    void render();
    void handleInput(float deltaTime);
    void handleKeyPress(sf::Keyboard::Key key);
    void setCameraOffset(const glm::vec2& offset) {
        cameraOffset = offset;
        needsResort = true;
    }

    void setProfiler(PerformanceProfiler* p) { profiler = p; }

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
