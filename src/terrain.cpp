#include "terrain.h"

#include <algorithm>
#include <numeric>
#include <random>

// Perlin Noise Implementation
PerlinNoise::PerlinNoise(unsigned int seed) {
    permutation.resize(256);

    // Initialize permutation array
    std::iota(permutation.begin(), permutation.end(), 0);

    // Shuffle using seed
    std::default_random_engine generator(seed);
    std::shuffle(permutation.begin(), permutation.end(), generator);

    // Duplicate for easier indexing
    permutation.insert(permutation.end(), permutation.begin(),
                       permutation.end());
}

double PerlinNoise::noise(double x, double y, double z) {
    int X = (int)floor(x) & 255;
    int Y = (int)floor(y) & 255;
    int Z = (int)floor(z) & 255;

    x -= floor(x);
    y -= floor(y);
    z -= floor(z);

    double u = fade(x);
    double v = fade(y);
    double w = fade(z);

    int A = permutation[X] + Y;
    int AA = permutation[A] + Z;
    int AB = permutation[A + 1] + Z;
    int B = permutation[X + 1] + Y;
    int BA = permutation[B] + Z;
    int BB = permutation[B + 1] + Z;

    return lerp(w,
                lerp(v,
                     lerp(u, grad(permutation[AA], x, y, z),
                          grad(permutation[BA], x - 1, y, z)),
                     lerp(u, grad(permutation[AB], x, y - 1, z),
                          grad(permutation[BB], x - 1, y - 1, z))),
                lerp(v,
                     lerp(u, grad(permutation[AA + 1], x, y, z - 1),
                          grad(permutation[BA + 1], x - 1, y, z - 1)),
                     lerp(u, grad(permutation[AB + 1], x, y - 1, z - 1),
                          grad(permutation[BB + 1], x - 1, y - 1, z - 1))));
}

double PerlinNoise::octaveNoise(double x, double y, double z, int octaves,
                                double persistence) {
    double total = 0;
    double frequency = 1;
    double amplitude = 1;
    double maxValue = 0;

    for (int i = 0; i < octaves; i++) {
        total += noise(x * frequency, y * frequency, z * frequency) * amplitude;
        maxValue += amplitude;
        amplitude *= persistence;
        frequency *= 2;
    }

    return total / maxValue;
}

// Terrain Generator Implementation
TerrainGenerator::TerrainGenerator(int w, int h, int d, unsigned int seed)
    : perlin(seed), width(w), height(h), depth(d) {
    blocks.resize(width, std::vector<std::vector<int>>(
                             height, std::vector<int>(depth, AIR)));
}

void TerrainGenerator::generateTerrain() {
    const double scale = 0.03;        // より大きくなだらかな地形
    const int seaLevel = height / 4;  // 海面を上げる（16レベル）

    for (int x = 0; x < width; x++) {
        for (int z = 0; z < depth; z++) {
            // なだらかな地形生成（見本に合わせる）
            double continentalNoise =
                perlin.octaveNoise(x * scale * 0.3, z * scale * 0.3, 0, 2, 0.8);
            double mountainNoise =
                perlin.octaveNoise(x * scale * 0.8, z * scale * 0.8, 0, 3, 0.6);
            double detailNoise =
                perlin.octaveNoise(x * scale * 2.0, z * scale * 2.0, 0, 2, 0.2);

            // なだらかで大きな地形特徴
            double combinedHeight = (continentalNoise + 0.2) * 0.7 +
                                    mountainNoise * 0.3 + detailNoise * 0.1;
            int surfaceHeight =
                seaLevel + (int)(combinedHeight * (height / 2.5));

            // Clamp height to valid range
            surfaceHeight = std::max(0, std::min(height - 1, surfaceHeight));

            // Generate column of blocks
            for (int y = 0; y < height; y++) {
                if (y <= surfaceHeight) {
                    blocks[x][y][z] =
                        static_cast<int>(getBlockType(x, y, z, surfaceHeight));
                } else if (y <= seaLevel) {
                    blocks[x][y][z] = WATER;  // Water level
                } else {
                    blocks[x][y][z] = AIR;
                }
            }
        }
    }
}

int TerrainGenerator::getBlock(int x, int y, int z) const {
    if (x < 0 || x >= width || y < 0 || y >= height || z < 0 || z >= depth) {
        return AIR;
    }
    return blocks[x][y][z];
}

TerrainGenerator::BlockType TerrainGenerator::getBlockType(int x, int y, int z,
                                                           int surfaceHeight) {
    const int seaLevel = height / 4;  // 生成時と同じ海面レベル (16)

    // Surface layer - 地表ブロックの決定
    if (y == surfaceHeight) {
        // 海面以下の地表の場合、SAND（海底）にする
        if (surfaceHeight <= seaLevel) {
            return SAND;  // 海底
        } else if (surfaceHeight <= seaLevel + 2) {
            return SAND;  // 海岸 (高度17-18)
        } else if (surfaceHeight <= seaLevel + 25) {
            return GRASS;  // 草ブロック - メインの地形 (高度19-41)
        } else {
            return SNOW;  // 高山の雪 (高度42以上)
        }
    }

    // 地下も草ブロックに統一（見本に合わせる）
    if (y < surfaceHeight) {
        return GRASS;
    }

    // 空気
    return AIR;
}
