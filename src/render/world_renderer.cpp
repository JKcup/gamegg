#include "render/world_renderer.h"
#include "render/mesh_generator.h"

void WorldRenderer::Build(
    World& world,
    const BlockRegistry& blockRegistry
) {
    Destroy();

    registry = &blockRegistry;

    for (const auto& entry : world.GetChunks()) {
        const ChunkPosition& position = entry.first;
        const Chunk& chunk = *entry.second;

        MeshData data = MeshGenerator::Generate(
            world,
            chunk,
            *registry
        );

        auto mesh = std::make_unique<ChunkMesh>();
        mesh->Upload(data);

        meshes.emplace(position, std::move(mesh));
    }
}

void WorldRenderer::Render() const {
    for (const auto& entry : meshes) {
        entry.second->Render();
    }
}

void WorldRenderer::Update(World& world) {
    if (!registry) {
        return;
    }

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

        MeshData data = MeshGenerator::Generate(
            world,
            chunk,
            *registry
        );

        meshIt->second->Upload(data);

        chunk.ClearMeshDirty();
    }
}

void WorldRenderer::Destroy() {
    meshes.clear();
    registry = nullptr;
}