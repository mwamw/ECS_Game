#pragma once
#include "chunk.hpp"
#include "../extern/FastNoiseLite.hpp"
#include <glm/glm.hpp>
class WorldGenSystem {
private:
    FastNoiseLite noise;
    FastNoiseLite caveNoise;
    int seed;

public:
    WorldGenSystem(int seed = 1337) : seed(seed) {
        // 地形噪声
        noise.SetSeed(seed);
        noise.SetNoiseType(FastNoiseLite::NoiseType_Perlin);
        noise.SetFrequency(0.02f);
        noise.SetFractalType(FastNoiseLite::FractalType_FBm);
        noise.SetFractalOctaves(4);
        
        // 洞穴噪声
        caveNoise.SetSeed(seed + 1);
        caveNoise.SetNoiseType(FastNoiseLite::NoiseType_OpenSimplex2);
        caveNoise.SetFrequency(0.05f);
    }

    // 生成单个区块的地形
    void GenerateChunk(Chunk& chunk) {
        glm::vec3 chunkPos = chunk.getPosition();
        float worldX = chunkPos.x * CHUNK_SIZE;
        float worldZ = chunkPos.z * CHUNK_SIZE;

        for (int x = 0; x < CHUNK_SIZE; x++) {
            for (int z = 0; z < CHUNK_SIZE; z++) {
                // 获取世界坐标
                float wx = worldX + x;
                float wz = worldZ + z;

                // 生成高度图 (范围 0 ~ CHUNK_HEIGHT)
                float heightNoise = noise.GetNoise(wx, wz);
                int terrainHeight = static_cast<int>((heightNoise + 1.0f) * 0.5f * CHUNK_HEIGHT * 0.6f) + 4;
                terrainHeight = glm::clamp(terrainHeight, 1, CHUNK_HEIGHT - 1);

                for (int y = 0; y < CHUNK_HEIGHT; y++) {
                    float wy = chunkPos.y * CHUNK_HEIGHT + y;
                    
                    // 洞穴生成
                    float cave = caveNoise.GetNoise(wx, wy, wz);
                    bool isCave = (cave > 0.6f) && (y > 2); // 不在最底层生成洞穴

                    if (y > terrainHeight || isCave) {
                        chunk.setBlock(x, y, z, BlockType::AIR);
                    }
                    else if (y == terrainHeight) {
                        chunk.setBlock(x, y, z, BlockType::GRASS);
                    }
                    else if (y >= terrainHeight - 3) {
                        chunk.setBlock(x, y, z, BlockType::DIRT);
                    }
                    else {
                        chunk.setBlock(x, y, z, BlockType::STONE);
                    }
                }
            }
        }
    }

    // 获取指定世界坐标的地形高度
    int GetTerrainHeight(float worldX, float worldZ) {
        float heightNoise = noise.GetNoise(worldX, worldZ);
        int terrainHeight = static_cast<int>((heightNoise + 1.0f) * 0.5f * CHUNK_HEIGHT * 0.6f) + 4;
        return glm::clamp(terrainHeight, 1, CHUNK_HEIGHT - 1);
    }

    void SetSeed(int newSeed) {
        seed = newSeed;
        noise.SetSeed(seed);
        caveNoise.SetSeed(seed + 1);
    }
};