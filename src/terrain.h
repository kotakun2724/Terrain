#pragma once
#include <cmath>
#include <vector>

// Simple Perlin Noise implementation for terrain generation
class PerlinNoise {
   private:
    std::vector<int> permutation;

    double fade(double t) { return t * t * t * (t * (t * 6 - 15) + 10); }

    double lerp(double t, double a, double b) { return a + t * (b - a); }

    double grad(int hash, double x, double y, double z) {
        int h = hash & 15;
        double u = h < 8 ? x : y;
        double v = h < 4 ? y : (h == 12 || h == 14 ? x : z);
        return ((h & 1) == 0 ? u : -u) + ((h & 2) == 0 ? v : -v);
    }

   public:
    PerlinNoise(unsigned int seed = 0);
    double noise(double x, double y, double z = 0.0);
    double octaveNoise(double x, double y, double z, int octaves,
                       double persistence = 0.5);
};

// Terrain generation using Perlin noise
class TerrainGenerator {
   private:
    PerlinNoise perlin;
    int width, height, depth;
    std::vector<std::vector<std::vector<int>>> blocks;

   public:
    enum BlockType { AIR = 0, GRASS = 1, WATER = 2, SAND = 3, SNOW = 4 };

    TerrainGenerator(int w, int h, int d, unsigned int seed = 0);
    void generateTerrain();
    int getBlock(int x, int y, int z) const;
    int getWidth() const { return width; }
    int getHeight() const { return height; }
    int getDepth() const { return depth; }

   private:
    int getHeightAt(int x, int z);
    BlockType getBlockType(int x, int y, int z, int surfaceHeight);
};
