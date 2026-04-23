#pragma once
#include <vector>
#include "../Mesh.h"
#include "chunk.hpp"

class ChunkMeshBuilder {
public:
    // 预定义的 6 个方向向量
    const glm::ivec3 faces[6] = {
        { 0,  0,  1}, // Front  (0)
        { 0,  0, -1}, // Back   (1)
        {-1,  0,  0}, // Left   (2)
        { 1,  0,  0}, // Right  (3)
        { 0,  1,  0}, // Top    (4)
        { 0, -1,  0}  // Bottom (5)
    };

    // 构建网格数据
    void BuildMesh(Chunk& chunk, std::vector<Vertex>& outVertices, std::vector<unsigned int>& outIndices) {
        int indexCount = 0;
        outVertices.clear();
        outIndices.clear();

        for (int x = 0; x < CHUNK_SIZE; x++) {
            for (int y = 0; y < CHUNK_HEIGHT; y++) {
                for (int z = 0; z < CHUNK_SIZE; z++) {
                    
                    uint8_t currentID = chunk.getBlock(x, y, z).id;
                    if (currentID == BlockType::AIR) continue;

                    // 检查 6 个面
                    for (int i = 0; i < 6; i++) {
                        int nx = x + faces[i].x;
                        int ny = y + faces[i].y;
                        int nz = z + faces[i].z;

                        // 如果邻居越界或是空气，绘制这个面
                        if(nx < 0 || nx >= CHUNK_SIZE ||
                           ny < 0 || ny >= CHUNK_HEIGHT ||
                           nz < 0 || nz >= CHUNK_SIZE) {
                            AddFace(outVertices, outIndices, x, y, z, i, currentID, indexCount);
                            continue;
                        }
                        uint8_t neighborID = chunk.getBlock(nx, ny, nz).id;

                        if (neighborID == BlockType::AIR) {
                            AddFace(outVertices, outIndices, x, y, z, i, currentID, indexCount);
                        }
                    }
                }
            }
        }
    }

private:
    // 根据方块类型获取UV偏移（假设16x16纹理图集）
    glm::vec2 GetBlockUV(uint8_t blockType, int faceIndex) {
        // 简单映射：每种方块占图集的一格
        // 实际项目中可以根据face区分顶面/侧面/底面纹理
        float tileSize = 1.0f / 3.0f; // 16x16 图集
        int tileX = blockType % 3;
        int tileY = blockType / 3;
        return glm::vec2(tileX * tileSize, tileY * tileSize);
    }

    void AddFace(std::vector<Vertex>& vertices, std::vector<unsigned int>& indices, 
                 int x, int y, int z, int faceIndex, uint8_t blockType, int& indexCounter) {
        
        Vertex v[4];
        glm::vec3 normal;
        
        // 获取UV基础偏移
        glm::vec2 uvBase = GetBlockUV(blockType, faceIndex);
        float ts = 1.0f / 3.0f; // tile size

        switch (faceIndex) {
            case 0: // Front (+Z)
                normal = glm::vec3(0, 0, 1);
                v[0].Position = glm::vec3(x,     y + 1, z + 1);
                v[1].Position = glm::vec3(x,     y,     z + 1);
                v[2].Position = glm::vec3(x + 1, y,     z + 1);
                v[3].Position = glm::vec3(x + 1, y + 1, z + 1);
                break;
            case 1: // Back (-Z)
                normal = glm::vec3(0, 0, -1);
                v[0].Position = glm::vec3(x + 1, y + 1, z);
                v[1].Position = glm::vec3(x + 1, y,     z);
                v[2].Position = glm::vec3(x,     y,     z);
                v[3].Position = glm::vec3(x,     y + 1, z);
                break;
            case 2: // Left (-X)
                normal = glm::vec3(-1, 0, 0);
                v[0].Position = glm::vec3(x, y + 1, z);
                v[1].Position = glm::vec3(x, y,     z);
                v[2].Position = glm::vec3(x, y,     z + 1);
                v[3].Position = glm::vec3(x, y + 1, z + 1);
                break;
            case 3: // Right (+X)
                normal = glm::vec3(1, 0, 0);
                v[0].Position = glm::vec3(x + 1, y + 1, z + 1);
                v[1].Position = glm::vec3(x + 1, y,     z + 1);
                v[2].Position = glm::vec3(x + 1, y,     z);
                v[3].Position = glm::vec3(x + 1, y + 1, z);
                break;
            case 4: // Top (+Y)
                normal = glm::vec3(0, 1, 0);
                v[0].Position = glm::vec3(x,     y + 1, z);
                v[1].Position = glm::vec3(x,     y + 1, z + 1);
                v[2].Position = glm::vec3(x + 1, y + 1, z + 1);
                v[3].Position = glm::vec3(x + 1, y + 1, z);
                break;
            case 5: // Bottom (-Y)
                normal = glm::vec3(0, -1, 0);
                v[0].Position = glm::vec3(x,     y, z + 1);
                v[1].Position = glm::vec3(x,     y, z);
                v[2].Position = glm::vec3(x + 1, y, z);
                v[3].Position = glm::vec3(x + 1, y, z + 1);
                break;
        }

        // 设置法线和UV
        v[0].Normal = normal; v[0].TexCoords = glm::vec2(uvBase.x,      uvBase.y + ts);
        v[1].Normal = normal; v[1].TexCoords = glm::vec2(uvBase.x,      uvBase.y);
        v[2].Normal = normal; v[2].TexCoords = glm::vec2(uvBase.x + ts, uvBase.y);
        v[3].Normal = normal; v[3].TexCoords = glm::vec2(uvBase.x + ts, uvBase.y + ts);

        // 添加顶点
        for (int i = 0; i < 4; i++) {
            vertices.push_back(v[i]);
        }

        // 添加索引 (两个三角形: 0-1-2, 0-2-3)
        indices.push_back(indexCounter + 0);
        indices.push_back(indexCounter + 1);
        indices.push_back(indexCounter + 2);
        indices.push_back(indexCounter + 0);
        indices.push_back(indexCounter + 2);
        indices.push_back(indexCounter + 3);
        
        indexCounter += 4;
    }
};