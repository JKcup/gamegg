
#include "world/world.h"

std::int64_t World::FloorDiv(
    std::int64_t value,
    std::int64_t divisor
) {
    std::int64_t result = value / divisor;
    std::int64_t remainder = value % divisor;

    if (remainder < 0) {
        --result;
    }

    return result;
}

std::int64_t World::FloorMod(
    std::int64_t value,
    std::int64_t divisor
) {
    std::int64_t result = value % divisor;

    if (result < 0) {
        result += divisor;
    }

    return result;
}

Chunk& World::CreateChunk(const ChunkPosition& position) {
    auto existing = chunks.find(position);

    if (existing != chunks.end()) {
        return *existing->second;
    }

    auto chunk = std::make_unique<Chunk>(position);
    Chunk& result = *chunk;

    chunks.emplace(position, std::move(chunk));

    // Новый чанк может закрыть грани соседних чанков.
    const ChunkPosition neighbors[] = {
        {position.x - 1, position.y, position.z},
        {position.x + 1, position.y, position.z},
        {position.x, position.y - 1, position.z},
        {position.x, position.y + 1, position.z},
        {position.x, position.y, position.z - 1},
        {position.x, position.y, position.z + 1}
    };

    for (const ChunkPosition& neighborPosition : neighbors) {
        Chunk* neighbor = GetChunk(neighborPosition);

        if (neighbor) {
            neighbor->MarkMeshDirty();
        }
    }

    return result;
}

bool World::RemoveChunk(const ChunkPosition& position) {
    auto it = chunks.find(position);

    if (it == chunks.end()) {
        return false;
    }

    // Соседние чанки должны открыть грани,
    // которые раньше закрывал удаляемый чанк.
    const ChunkPosition neighbors[] = {
        {position.x - 1, position.y, position.z},
        {position.x + 1, position.y, position.z},
        {position.x, position.y - 1, position.z},
        {position.x, position.y + 1, position.z},
        {position.x, position.y, position.z - 1},
        {position.x, position.y, position.z + 1}
    };

    // Сначала помечаем соседей.
    for (const ChunkPosition& neighborPosition : neighbors) {
        Chunk* neighbor = GetChunk(neighborPosition);

        if (neighbor) {
            neighbor->MarkMeshDirty();
        }
    }

    // Затем удаляем сам чанк.
    chunks.erase(it);

    return true;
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

Block World::GetBlock(std::int64_t worldX, std::int64_t worldY, std::int64_t worldZ) const {

    ChunkPosition chunkPos{
        FloorDiv(worldX, Chunk::SIZE),
        FloorDiv(worldY, Chunk::SIZE),
        FloorDiv(worldZ, Chunk::SIZE)
    };

    const Chunk* chunk = GetChunk(chunkPos);

    if (!chunk) {
        return Block{};
    }

    const int localX = static_cast<int>(
        FloorMod(worldX, Chunk::SIZE)
    );

    const int localY = static_cast<int>(
        FloorMod(worldY, Chunk::SIZE)
    );

    const int localZ = static_cast<int>(
        FloorMod(worldZ, Chunk::SIZE)
    );

    return chunk->GetBlock(localX, localY, localZ);
}

bool World::SetBlock(
    std::int64_t worldX,
    std::int64_t worldY,
    std::int64_t worldZ,
    BlockType type
) {
    ChunkPosition chunkPos{
        FloorDiv(worldX, Chunk::SIZE),
        FloorDiv(worldY, Chunk::SIZE),
        FloorDiv(worldZ, Chunk::SIZE)
    };

    Chunk* chunk = GetChunk(chunkPos);

    if (!chunk) {
        return false;
    }

    const int localX = static_cast<int>(
        FloorMod(worldX, Chunk::SIZE)
    );

    const int localY = static_cast<int>(
        FloorMod(worldY, Chunk::SIZE)
    );

    const int localZ = static_cast<int>(
        FloorMod(worldZ, Chunk::SIZE)
    );

    Block& block = chunk->GetBlockMutable(
        localX, localY, localZ
    );

    if (block.type == type) {
        return false;
    }

    block.type = type;
    chunk->MarkMeshDirty();

    if (localX == 0) {
        if (Chunk* neighbor = GetChunk({
            chunkPos.x - 1, chunkPos.y, chunkPos.z
        })) {
            neighbor->MarkMeshDirty();
        }
    }

    if (localX == Chunk::SIZE - 1) {
        if (Chunk* neighbor = GetChunk({
            chunkPos.x + 1, chunkPos.y, chunkPos.z
        })) {
            neighbor->MarkMeshDirty();
        }
    }

    if (localY == 0) {
        if (Chunk* neighbor = GetChunk({
            chunkPos.x, chunkPos.y - 1, chunkPos.z
        })) {
            neighbor->MarkMeshDirty();
        }
    }

    if (localY == Chunk::SIZE - 1) {
        if (Chunk* neighbor = GetChunk({
            chunkPos.x, chunkPos.y + 1, chunkPos.z
        })) {
            neighbor->MarkMeshDirty();
        }
    }

    if (localZ == 0) {
        if (Chunk* neighbor = GetChunk({
            chunkPos.x, chunkPos.y, chunkPos.z - 1
        })) {
            neighbor->MarkMeshDirty();
        }
    }

    if (localZ == Chunk::SIZE - 1) {
        if (Chunk* neighbor = GetChunk({
            chunkPos.x, chunkPos.y, chunkPos.z + 1
        })) {
            neighbor->MarkMeshDirty();
        }
    }

    return true;
}

void World::CreateTestWorld(const ChunkPosition& center) {
    for (int z = -1; z <= 1; ++z) {
        for (int x = -1; x <= 1; ++x) {
            ChunkPosition position{
                center.x + x,
                center.y,
                center.z + z
            };

            Chunk& chunk = CreateChunk(position);

            if (x == 0 && z == 0) {
                chunk.Fill(BlockType::Grass);
            } else {
                chunk.Fill(BlockType::Stone);
            }
        }
    }
}