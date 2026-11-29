#include "render/world_renderer.h"
#include "render/mesh_generator.h"

void WorldRenderer::Build(const World& world) {
    Destroy();

    for (const auto& entry : world.GetChunks()) {
        const ChunkPosition& position = entry.first;
        const Chunk& chunk = *entry.second;

        MeshData data = MeshGenerator::Generate(world, chunk);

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

void WorldRenderer::Destroy() {
    meshes.clear();
}