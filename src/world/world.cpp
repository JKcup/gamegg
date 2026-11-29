#include "world/world.h"

int World::FloorDiv(int value, int divisor) {
    int result = value / divisor;
    int remainder = value % divisor;

    if (remainder < 0) {
        --result;
    }

    return result;
}

int World::FloorMod(int value, int divisor) {
    int result = value % divisor;

    if (result < 0) {
        result += divisor;
    }

    return result;
}

Chunk& World::CreateChunk(const ChunkPosition& position) {
    auto chunk = std::make_unique<Chunk>(position);
    Chunk& result = *chunk;

    chunks[position] = std::move(chunk);

    return result;
}

Chunk* World::GetChunk(const ChunkPosition& position) {
    auto it = chunks.find(position);

    if (it == chunks.end()) {
        return nullptr;
    }

    return it->second.get();
}

const Chunk* World::GetChunk(const ChunkPosition& position) const {
    auto it = chunks.find(position);

    if (it == chunks.end()) {
        return nullptr;
    }

    return it->second.get();
}

Block World::GetBlock(int worldX, int worldY, int worldZ) const {
    ChunkPosition chunkPos{
        FloorDiv(worldX, Chunk::SIZE),
        FloorDiv(worldY, Chunk::SIZE),
        FloorDiv(worldZ, Chunk::SIZE)
    };

    const Chunk* chunk = GetChunk(chunkPos);

    if (!chunk) {
        return Block{};
    }

    int localX = FloorMod(worldX, Chunk::SIZE);
    int localY = FloorMod(worldY, Chunk::SIZE);
    int localZ = FloorMod(worldZ, Chunk::SIZE);

    return chunk->GetBlock(localX, localY, localZ);
}

void World::CreateTestWorld() {
    for (int z = -1; z <= 1; ++z) {
        for (int x = -1; x <= 1; ++x) {
            ChunkPosition position{x, 0, z};

            Chunk& chunk = CreateChunk(position);

            if (x == 0 && z == 0) {
                chunk.Fill(BlockType::Grass);
            } else {
                chunk.Fill(BlockType::Stone);
            }
        }
    }
}