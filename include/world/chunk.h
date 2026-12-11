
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
    friend class World;

    ChunkPosition position;

    std::array<Block, BLOCK_COUNT> blocks{};

    bool meshDirty = true;

    Block& GetBlockMutable(int x, int y, int z);

    void Fill(BlockType type);

public:
    explicit Chunk(const ChunkPosition& position);

    const ChunkPosition& GetPosition() const;

    const Block& GetBlock(int x, int y, int z) const;

    bool IsMeshDirty() const;
    void MarkMeshDirty();
    void ClearMeshDirty();
};
