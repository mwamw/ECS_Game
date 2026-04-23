#pragma once
#include <string_view>
#include <unordered_map>
#include <memory>
#include <vector>
#include <queue>
#include <glm/glm.hpp>
#include <glad/glad.h>
#include "chunk.hpp"
#include "ChunkMesh.hpp"
#include "WorldGenSystem.hpp"
#include "Model.h"
#include "GLMHash.hpp"
#include "../Mesh.h"
#include <glm/gtc/matrix_transform.hpp>

// 区块渲染数据：直接使用 Mesh
struct ChunkRenderData {
    std::unique_ptr<Mesh> mesh;
    bool isReady = false;
};

class ChunkManager {
private:
    // 使用 ivec3 作为 key (区块坐标)
    std::unordered_map<glm::ivec3, std::unique_ptr<Chunk>, GLMHash> chunks;
    std::unordered_map<glm::ivec3, ChunkRenderData, GLMHash> renderData;

    WorldGenSystem worldGen;
    ChunkMeshBuilder meshBuilder;

    int renderDistance = 4;  // 渲染距离（区块数）
    glm::ivec3 lastPlayerChunk = glm::ivec3(0, 0, 0);

    // 待处理队列
    std::queue<glm::ivec3> chunksToGenerate;
    std::queue<glm::ivec3> chunksToMesh;
    unsigned int meshID;
public:
    ChunkManager(std::string_view texturepath,std::string_view directory,int seed = 1337) : worldGen(seed)
    {
        meshID = Model::TextureFromFile(texturepath.data(), directory.data());
    }

    ~ChunkManager() {
        // Mesh 类自动管理 OpenGL 资源，无需手动清理
        renderData.clear();
    }

    // 更新：根据玩家位置加载/卸载区块
    void Update(const glm::vec3& playerPos) {
        // 计算玩家所在区块坐标
        glm::ivec3 playerChunk = WorldToChunkCoord(playerPos);

        // 如果玩家移动到新区块，重新计算需要加载的区块
        if (playerChunk != lastPlayerChunk) {
            lastPlayerChunk = playerChunk;
            UpdateLoadedChunks(playerChunk);
        }

        // 每帧处理一些待生成的区块（避免卡顿）
        ProcessGenerationQueue(2);  // 每帧最多生成2个区块
        ProcessMeshQueue(2);        // 每帧最多构建2个网格
    }

    // 渲染所有可见区块
    void Render(Shader& shader) {
        // 绑定体素纹理
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, meshID);
        shader.SetInt("material.texture_diffuse1", 0);

        for (auto& [pos, data] : renderData) {
            if (!data.isReady || !data.mesh) continue;

            // 计算区块世界位置
            glm::mat4 model = glm::translate(glm::mat4(1.0f),
                glm::vec3(pos.x * CHUNK_SIZE, pos.y * CHUNK_HEIGHT, pos.z * CHUNK_SIZE));
            shader.SetMat4("model", model);

            // 使用 Mesh 类绘制
            data.mesh->Draw(shader);
        }
    }

    // 获取指定位置的方块
    Block* GetBlock(int worldX, int worldY, int worldZ) {
        glm::ivec3 chunkPos = glm::ivec3(
            worldX < 0 ? (worldX - CHUNK_SIZE + 1) / CHUNK_SIZE : worldX / CHUNK_SIZE,
            worldY < 0 ? (worldY - CHUNK_HEIGHT + 1) / CHUNK_HEIGHT : worldY / CHUNK_HEIGHT,
            worldZ < 0 ? (worldZ - CHUNK_SIZE + 1) / CHUNK_SIZE : worldZ / CHUNK_SIZE
        );

        auto it = chunks.find(chunkPos);
        if (it == chunks.end()) return nullptr;

        int localX = ((worldX % CHUNK_SIZE) + CHUNK_SIZE) % CHUNK_SIZE;
        int localY = ((worldY % CHUNK_HEIGHT) + CHUNK_HEIGHT) % CHUNK_HEIGHT;
        int localZ = ((worldZ % CHUNK_SIZE) + CHUNK_SIZE) % CHUNK_SIZE;

        return &it->second->getBlock(localX, localY, localZ);
    }

    // 设置方块
    void SetBlock(int worldX, int worldY, int worldZ, BlockType type) {
        glm::ivec3 chunkPos = glm::ivec3(
            worldX < 0 ? (worldX - CHUNK_SIZE + 1) / CHUNK_SIZE : worldX / CHUNK_SIZE,
            worldY < 0 ? (worldY - CHUNK_HEIGHT + 1) / CHUNK_HEIGHT : worldY / CHUNK_HEIGHT,
            worldZ < 0 ? (worldZ - CHUNK_SIZE + 1) / CHUNK_SIZE : worldZ / CHUNK_SIZE
        );

        auto it = chunks.find(chunkPos);
        if (it == chunks.end()) return;

        int localX = ((worldX % CHUNK_SIZE) + CHUNK_SIZE) % CHUNK_SIZE;
        int localY = ((worldY % CHUNK_HEIGHT) + CHUNK_HEIGHT) % CHUNK_HEIGHT;
        int localZ = ((worldZ % CHUNK_SIZE) + CHUNK_SIZE) % CHUNK_SIZE;

        it->second->setBlock(localX, localY, localZ, type);

        // 标记需要重建网格
        chunksToMesh.push(chunkPos);

        // 如果修改的是边界方块，相邻区块也需要重建
        if (localX == 0) chunksToMesh.push(chunkPos + glm::ivec3(-1, 0, 0));
        if (localX == CHUNK_SIZE - 1) chunksToMesh.push(chunkPos + glm::ivec3(1, 0, 0));
        if (localZ == 0) chunksToMesh.push(chunkPos + glm::ivec3(0, 0, -1));
        if (localZ == CHUNK_SIZE - 1) chunksToMesh.push(chunkPos + glm::ivec3(0, 0, 1));
    }

    void SetRenderDistance(int distance) {
        renderDistance = distance;
    }

    int GetLoadedChunkCount() const {
        return static_cast<int>(chunks.size());
    }

private:
    // 世界坐标转区块坐标
    glm::ivec3 WorldToChunkCoord(const glm::vec3& worldPos) {
        return glm::ivec3(
            static_cast<int>(floor(worldPos.x / CHUNK_SIZE)),
            0,  // 简化：只处理Y=0层的区块
            static_cast<int>(floor(worldPos.z / CHUNK_SIZE))
        );
    }

    // 更新需要加载的区块列表
    void UpdateLoadedChunks(const glm::ivec3& centerChunk) {
        std::unordered_map<glm::ivec3, bool, GLMHash> neededChunks;

        // 标记需要的区块
        for (int x = -renderDistance; x <= renderDistance; x++) {
            for (int z = -renderDistance; z <= renderDistance; z++) {
                glm::ivec3 pos = centerChunk + glm::ivec3(x, 0, z);
                neededChunks[pos] = true;

                // 如果区块不存在，加入生成队列
                if (chunks.find(pos) == chunks.end()) {
                    chunksToGenerate.push(pos);
                }
            }
        }

        // 卸载不需要的区块
        std::vector<glm::ivec3> toRemove;
        for (auto& [pos, chunk] : chunks) {
            if (neededChunks.find(pos) == neededChunks.end()) {
                toRemove.push_back(pos);
            }
        }

        for (auto& pos : toRemove) {
            // 清理渲染数据 (Mesh 自动释放)
            renderData.erase(pos);
            chunks.erase(pos);
        }
    }

    // 处理区块生成队列
    void ProcessGenerationQueue(int maxCount) {
        int processed = 0;
        while (!chunksToGenerate.empty() && processed < maxCount) {
            glm::ivec3 pos = chunksToGenerate.front();
            chunksToGenerate.pop();

            if (chunks.find(pos) != chunks.end()) continue;

            // 创建并生成区块
            auto chunk = std::make_unique<Chunk>(glm::vec3(pos));
            worldGen.GenerateChunk(*chunk);
            chunks[pos] = std::move(chunk);

            // 加入网格构建队列
            chunksToMesh.push(pos);
            processed++;
        }
    }

    // 处理网格构建队列
    void ProcessMeshQueue(int maxCount) {
        int processed = 0;
        while (!chunksToMesh.empty() && processed < maxCount) {
            glm::ivec3 pos = chunksToMesh.front();
            chunksToMesh.pop();

            auto it = chunks.find(pos);
            if (it == chunks.end()) continue;

            // 构建网格
            std::vector<Vertex> vertices;
            std::vector<unsigned int> indices;
            meshBuilder.BuildMesh(*it->second, vertices, indices);

            // 创建 Mesh 对象
            CreateMesh(pos, vertices, indices);
            processed++;
        }
    }

    // 创建区块网格
    void CreateMesh(const glm::ivec3& pos, std::vector<Vertex>& vertices,
                    std::vector<unsigned int>& indices) {
        ChunkRenderData& data = renderData[pos];

        if (vertices.empty() || indices.empty()) {
            data.mesh.reset();
            data.isReady = false;
            return;
        }

        // 直接创建 Mesh 对象，它会自动设置 VAO/VBO/EBO
        Texture texture;
        texture.id = meshID;
        texture.type = "texture_diffuse";
        texture.path = "chunk_texture";
        data.mesh = std::make_unique<Mesh>(vertices, indices, std::vector<Texture>{texture});
        data.isReady = true;
    }
};
