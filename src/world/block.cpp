#include "world/block.h"

bool Block::IsAir() const {
    return type == BlockType::Air;
}