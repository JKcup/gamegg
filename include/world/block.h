#pragma once

#include <cstdint>

enum class BlockType : uint8_t {
    Air = 0,
    Dirt,
    Grass,
    Stone
};

struct Block {
    BlockType type = BlockType::Air;

    bool IsAir() const;
};