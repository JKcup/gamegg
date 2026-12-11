
#include "world/chunk.h"

#include <cassert>

Chunk::Chunk(const ChunkPosition& pos)
    : position(pos) {
}

const ChunkPosition& Chunk::GetPosition() const {
    return position;
}

Block& Chunk::GetBlockMutable(int x, int y, int z) {
    assert(x >= 0 && x < SIZE);
    assert(y >= 0 && y < SIZE);
    assert(z >= 0 && z < SIZE);

    const int index = x + SIZE * (y + SIZE * z);
    return blocks[index];
}

const Block& Chunk::GetBlock(int x, int y, int z) const {
    assert(x >= 0 && x < SIZE);
    assert(y >= 0 && y < SIZE);
    assert(z >= 0 && z < SIZE);

    const int index = x + SIZE * (y + SIZE * z);
    return blocks[index];
}

void Chunk::Fill(BlockType type) {
    for (Block& block : blocks) {
        block.type = type;
    }

    MarkMeshDirty();
}

bool Chunk::IsMeshDirty() const {
    return meshDirty;
}

void Chunk::MarkMeshDirty() {
    meshDirty = true;
}

void Chunk::ClearMeshDirty() {
    meshDirty = false;
}
