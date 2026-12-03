
#include "render/world_renderer.h"
#include "render/mesh_generator.h"
#include <glad/gl.h>

#include <chrono>

void WorldRenderer::Build(
    World& world,
    const BlockRegistry& blockRegistry
) {
    Destroy();

    stats = {};
    registry = &blockRegistry;

    for (const auto& entry : world.GetChunks()) {
        const ChunkPosition& position = entry.first;
        Chunk& chunk = *entry.second;

        const auto generationStart =
            std::chrono::steady_clock::now();

        MeshData data = MeshGenerator::Generate(
            world,
            chunk,
            *registry
        );

        const auto generationEnd =
            std::chrono::steady_clock::now();

        auto mesh = std::make_unique<ChunkMesh>();
        mesh->Upload(data);

        const auto uploadEnd =
            std::chrono::steady_clock::now();

        const double generationMs =
            std::chrono::duration<double, std::milli>(
                generationEnd - generationStart
            ).count();

        const double uploadMs =
            std::chrono::duration<double, std::milli>(
                uploadEnd - generationEnd
            ).count();

        stats.meshGenerationTimeMs += generationMs;
        stats.meshUploadTimeMs += uploadMs;
        stats.meshBuildTimeMs += generationMs + uploadMs;

        chunk.ClearMeshDirty();

        meshes.emplace(position, std::move(mesh));

        ++stats.totalMeshRebuilds;
    }

    RefreshCounts(world);
}


void WorldRenderer::Render(
    const DVec3& cameraPosition,
    GLint chunkOffsetLocation
) const {
    for (const auto& entry : meshes) {
        const ChunkPosition& position = entry.first;

        // Абсолютная позиция начала чанка.
        // Умножение выполняется в double, а не в int64.
        const double chunkX =
            static_cast<double>(position.x) * Chunk::SIZE;

        const double chunkY =
            static_cast<double>(position.y) * Chunk::SIZE;

        const double chunkZ =
            static_cast<double>(position.z) * Chunk::SIZE;

        // Вычисляем смещение относительно камеры.
        // До этого момента сохраняем точность double.
        const float offsetX = static_cast<float>(
            chunkX - cameraPosition.x
        );

        const float offsetY = static_cast<float>(
            chunkY - cameraPosition.y
        );

        const float offsetZ = static_cast<float>(
            chunkZ - cameraPosition.z
        );

        // Передаём смещение текущего чанка в шейдер.
        glUniform3f(
            chunkOffsetLocation,
            offsetX,
            offsetY,
            offsetZ
        );

        entry.second->Render();
    }
}


void WorldRenderer::Update(World& world) {
    stats.rebuiltMeshesThisFrame = 0;

    stats.meshGenerationTimeMs = 0.0;
    stats.meshUploadTimeMs = 0.0;
    stats.meshBuildTimeMs = 0.0;

    if (!registry) {
        return;
    }

    // Удаляем GPU-меши чанков, которых больше нет в World.
    for (auto it = meshes.begin(); it != meshes.end();) {
        if (!world.GetChunk(it->first)) {
            it = meshes.erase(it);
        } else {
            ++it;
        }
    }

    // Создаём и обновляем меши существующих чанков.
    for (const auto& entry : world.GetChunks()) {
        const ChunkPosition& position = entry.first;
        Chunk& chunk = *entry.second;

        auto meshIt = meshes.find(position);

        if (meshIt == meshes.end()) {
            auto mesh = std::make_unique<ChunkMesh>();

            meshIt = meshes.emplace(
                position,
                std::move(mesh)
            ).first;

            chunk.MarkMeshDirty();
        }

        if (!chunk.IsMeshDirty()) {
            continue;
        }

        const auto generationStart =
            std::chrono::steady_clock::now();

        MeshData data = MeshGenerator::Generate(
            world,
            chunk,
            *registry
        );

        const auto generationEnd =
            std::chrono::steady_clock::now();

        meshIt->second->Upload(data);

        const auto uploadEnd =
            std::chrono::steady_clock::now();

        const double generationMs =
            std::chrono::duration<double, std::milli>(
                generationEnd - generationStart
            ).count();

        const double uploadMs =
            std::chrono::duration<double, std::milli>(
                uploadEnd - generationEnd
            ).count();

        stats.meshGenerationTimeMs += generationMs;
        stats.meshUploadTimeMs += uploadMs;
        stats.meshBuildTimeMs += generationMs + uploadMs;

        chunk.ClearMeshDirty();

        ++stats.rebuiltMeshesThisFrame;
        ++stats.totalMeshRebuilds;
    }

    RefreshCounts(world);
}

void WorldRenderer::RefreshCounts(const World& world) {
    stats.worldChunkCount = world.GetChunks().size();
    stats.gpuMeshCount = meshes.size();

    stats.vertexCount = 0;
    stats.indexCount = 0;

    for (const auto& entry : meshes) {
        const ChunkMesh& mesh = *entry.second;

        stats.vertexCount += mesh.GetVertexCount();
        stats.indexCount += mesh.GetIndexCount();
    }
}

void WorldRenderer::Destroy() {
    meshes.clear();
    registry = nullptr;

    stats = {};
}
