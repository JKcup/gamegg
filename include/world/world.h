
#pragma once

#include "world/chunk.h"

#include <cstdint>
#include <memory>
#include <unordered_map>

class World {
private:
    std::unordered_map<
        ChunkPosition,
        std::unique_ptr<Chunk>,
        ChunkPositionHash
    > chunks;

    static std::int64_t FloorDiv(
        std::int64_t value,
        std::int64_t divisor
    );

    static std::int64_t FloorMod(
        std::int64_t value,
        std::int64_t divisor
    );

public:
    Chunk& CreateChunk(const ChunkPosition& position);

    bool RemoveChunk(const ChunkPosition& position);

    Chunk* GetChunk(const ChunkPosition& position);
    const Chunk* GetChunk(const ChunkPosition& position) const;

    Block GetBlock(
        std::int64_t worldX,
        std::int64_t worldY,
        std::int64_t worldZ
    ) const;

    bool SetBlock(
        std::int64_t worldX,
        std::int64_t worldY,
        std::int64_t worldZ,
        BlockType type
    );

    const auto& GetChunks() const {
        return chunks;
    }

    void CreateTestWorld(const ChunkPosition& center = {});
};
