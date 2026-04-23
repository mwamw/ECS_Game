#pragma once
#include <cstdint>

// 保持块数据极小！1个字节 = 256种方块。
// 如果用 class Block { bool isActive; int id; ... } 会浪费大量内存。
struct Block {
    uint8_t id; // 0 = Air, 1 = Dirt, 2 = Grass, 3 = Stone

    bool IsActive() const { return id != 0; }
};