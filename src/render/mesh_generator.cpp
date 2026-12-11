
#include "render/mesh_generator.h"

#include <cstdint>

namespace {
    constexpr float TILE_SIZE = 64.0f;
    constexpr float TILE_PIXEL_SIZE = 63.0f;

    struct FaceVertex {
        float x, y, z;
        float u, v;
    };

    struct Face {
        int dx, dy, dz;
        FaceVertex vertices[4];
    };

    FaceVertex MakeVertex(
        float x, float y, float z,
        float u, float v
    ) {
        return {x, y, z, u, v};
    }

    const TextureReference& GetFaceTexture(
        const BlockTextures& textures,
        int dx,
        int dy,
        int dz
    ) {
        if (dx < 0) return textures.nx;
        if (dx > 0) return textures.px;
        if (dy < 0) return textures.ny;
        if (dy > 0) return textures.py;
        if (dz < 0) return textures.nz;

        return textures.pz;
    }

    void AddFace(
        MeshData& mesh,
        const Face& face,
        int atlasTile,
        float atlasWidth,
        float blockX,
        float blockY,
        float blockZ
    ) {
        const uint32_t start =
            static_cast<uint32_t>(mesh.vertices.size());

        for (const FaceVertex& vertex : face.vertices) {
            const float pixelX =
                atlasTile * TILE_SIZE +
                0.5f +
                vertex.u * TILE_PIXEL_SIZE;

            const float atlasU = pixelX / atlasWidth;

            mesh.vertices.push_back({
                blockX + vertex.x,
                blockY + vertex.y,
                blockZ + vertex.z,

                1.0f, 1.0f, 1.0f,

                atlasU,
                vertex.v
            });
        }

        mesh.indices.push_back(start + 0);
        mesh.indices.push_back(start + 1);
        mesh.indices.push_back(start + 2);

        mesh.indices.push_back(start + 2);
        mesh.indices.push_back(start + 3);
        mesh.indices.push_back(start + 0);
    }
}

MeshData MeshGenerator::Generate(
    const World& world,
    const Chunk& chunk,
    const BlockRegistry& registry
) {
    MeshData mesh;

    const ChunkPosition& chunkPos = chunk.GetPosition();

    const std::int64_t offsetX =
        chunkPos.x * static_cast<std::int64_t>(Chunk::SIZE);

    const std::int64_t offsetY =
        chunkPos.y * static_cast<std::int64_t>(Chunk::SIZE);

    const std::int64_t offsetZ =
        chunkPos.z * static_cast<std::int64_t>(Chunk::SIZE);

    const float atlasWidth =
        static_cast<float>(registry.GetAtlasWidth());

    if (atlasWidth <= 0.0f) {
        return mesh;
    }

    const Face faces[] = {
        // -X
        {
            -1, 0, 0,
            {
                MakeVertex(0,0,0, 0,0),
                MakeVertex(0,0,1, 1,0),
                MakeVertex(0,1,1, 1,1),
                MakeVertex(0,1,0, 0,1)
            }
        },

        // +X
        {
            1, 0, 0,
            {
                MakeVertex(1,0,1, 0,0),
                MakeVertex(1,0,0, 1,0),
                MakeVertex(1,1,0, 1,1),
                MakeVertex(1,1,1, 0,1)
            }
        },

        // -Y
        {
            0, -1, 0,
            {
                MakeVertex(0,0,1, 0,0),
                MakeVertex(0,0,0, 1,0),
                MakeVertex(1,0,0, 1,1),
                MakeVertex(1,0,1, 0,1)
            }
        },

        // +Y
        {
            0, 1, 0,
            {
                MakeVertex(0,1,0, 0,0),
                MakeVertex(0,1,1, 1,0),
                MakeVertex(1,1,1, 1,1),
                MakeVertex(1,1,0, 0,1)
            }
        },

        // -Z
        {
            0, 0, -1,
            {
                MakeVertex(1,0,0, 0,0),
                MakeVertex(0,0,0, 1,0),
                MakeVertex(0,1,0, 1,1),
                MakeVertex(1,1,0, 0,1)
            }
        },

        // +Z
        {
            0, 0, 1,
            {
                MakeVertex(0,0,1, 0,0),
                MakeVertex(1,0,1, 1,0),
                MakeVertex(1,1,1, 1,1),
                MakeVertex(0,1,1, 0,1)
            }
        }
    };

    for (int z = 0; z < Chunk::SIZE; ++z) {
        for (int y = 0; y < Chunk::SIZE; ++y) {
            for (int x = 0; x < Chunk::SIZE; ++x) {
                const Block& block = chunk.GetBlock(x, y, z);

                const BlockDefinition* definition =
                    registry.Get(block.type);

                if (
                    !definition ||
                    definition->renderMode == RenderMode::None
                ) {
                    continue;
                }

                // Мировые координаты нужны только для поиска соседей.
                const std::int64_t worldX = offsetX + x;
                const std::int64_t worldY = offsetY + y;
                const std::int64_t worldZ = offsetZ + z;

                for (const Face& face : faces) {
                    const Block neighbor = world.GetBlock(
                        worldX + face.dx,
                        worldY + face.dy,
                        worldZ + face.dz
                    );

                    const BlockDefinition* neighborDefinition =
                        registry.Get(neighbor.type);

                    if (
                        neighborDefinition &&
                        neighborDefinition->renderMode == RenderMode::Opaque
                    ) {
                        continue;
                    }

                    const TextureReference& texture =
                        GetFaceTexture(
                            definition->textures,
                            face.dx,
                            face.dy,
                            face.dz
                        );

                    // Вершины теперь находятся в локальных координатах чанка.
                    AddFace(
                        mesh,
                        face,
                        texture.atlasTile,
                        atlasWidth,
                        static_cast<float>(x),
                        static_cast<float>(y),
                        static_cast<float>(z)
                    );
                }
            }
        }
    }

    return mesh;
}
