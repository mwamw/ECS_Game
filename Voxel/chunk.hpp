#pragma once 
#include "Block.hpp"
#include "glm/fwd.hpp"
#include "glm/ext/vector_float3.hpp"
// 定义区块大小 (2的幂次方以便于位运算优化，这里为了教学清晰用乘除)
constexpr int CHUNK_SIZE = 16;
constexpr int CHUNK_HEIGHT = 16; // 某些游戏(如MC)这里是256，我们先做16x16x16的堆叠
constexpr int CHUNK_VOL = CHUNK_SIZE * CHUNK_HEIGHT * CHUNK_SIZE;
enum BlockType : uint8_t {
    AIR = 0,
    DIRT = 1,
    GRASS = 2,
    STONE = 3
};
class Chunk{
    private:
        glm::vec3 position;
        std::vector<Block> blocks;
        bool isdirty=false;
    public:
        Chunk(const glm::vec3& pos)
         : position(pos)
        {
            blocks.resize(CHUNK_VOL);
        }
        Block& getBlock(int x, int y, int z){
            int index = y * CHUNK_SIZE * CHUNK_SIZE + z * CHUNK_SIZE + x;
            return blocks[index];
        }
        void setBlock(int x, int y, int z, BlockType type){
            int index =  y * CHUNK_SIZE * CHUNK_SIZE + z * CHUNK_SIZE + x;
            blocks[index].id = static_cast<uint8_t>(type);
            isdirty=true;
        }
        glm::vec3 getPosition() const {
            return position;
        }
};