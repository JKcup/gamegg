#pragma once

#include "world/block.h"
#include "world/chunk_position.h"

#include <array>
#include <cstddef>
#include <cstdint>

class Chunk {
public:
    static constexpr int SIZE = 16;
    static constexpr int BLOCK_COUNT = SIZE * SIZE * SIZE;

private:
    ChunkPosition position;

    std::array<Block, BLOCK_COUNT> blocks{};

    bool meshDirty = true;

public:
    explicit Chunk(const ChunkPosition& position);

    const ChunkPosition& GetPosition() const;

    Block& GetBlock(int x, int y, int z);
    const Block& GetBlock(int x, int y, int z) const;

    void Fill(BlockType type);

    bool IsMeshDirty() const;
    void MarkMeshDirty();
    void ClearMeshDirty();
};