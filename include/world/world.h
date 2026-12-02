
#pragma once

#include "world/chunk.h"

#include <memory>
#include <unordered_map>

class World {
private:
    std::unordered_map<
        ChunkPosition,
        std::unique_ptr<Chunk>,
        ChunkPositionHash
    > chunks;

    static int FloorDiv(int value, int divisor);
    static int FloorMod(int value, int divisor);

public:
    Chunk& CreateChunk(const ChunkPosition& position);

    bool RemoveChunk(const ChunkPosition& position);

    Chunk* GetChunk(const ChunkPosition& position);
    const Chunk* GetChunk(const ChunkPosition& position) const;

    Block GetBlock(int worldX, int worldY, int worldZ) const;

    bool SetBlock(
        int worldX,
        int worldY,
        int worldZ,
        BlockType type
    );

    const auto& GetChunks() const {
        return chunks;
    }

    void CreateTestWorld();
};
