#include "render/mesh_generator.h"

namespace {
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
        int tile,
        float u, float v
    ) {
        constexpr float atlasWidth = 384.0f;
        constexpr float tileSize = 64.0f;

        // Центры крайних пикселей ячейки.
        float pixelX = tile * tileSize + 0.5f + u * 63.0f;

        return {
            x, y, z,
            pixelX / atlasWidth,
            v
        };
    }

    void AddFace(
        MeshData& mesh,
        const Face& face,
        float worldX,
        float worldY,
        float worldZ,
        float r,
        float g,
        float b
    ) {
        uint32_t start = static_cast<uint32_t>(mesh.vertices.size());

        for (const FaceVertex& vertex : face.vertices) {
            mesh.vertices.push_back({
                vertex.x + worldX,
                vertex.y + worldY,
                vertex.z + worldZ,
                r, g, b,
                vertex.u, vertex.v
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
    const Chunk& chunk
) {
    MeshData mesh;

    const ChunkPosition& chunkPos = chunk.GetPosition();

    const int offsetX = chunkPos.x * Chunk::SIZE;
    const int offsetY = chunkPos.y * Chunk::SIZE;
    const int offsetZ = chunkPos.z * Chunk::SIZE;

    const Face faces[] = {
        // -X -> 0
        {
            -1, 0, 0,
            {
                MakeVertex(0,0,0, 0, 0,0),
                MakeVertex(0,0,1, 0, 1,0),
                MakeVertex(0,1,1, 0, 1,1),
                MakeVertex(0,1,0, 0, 0,1)
            }
        },

        // +X -> 2
        {
            1, 0, 0,
            {
                MakeVertex(1,0,1, 2, 0,0),
                MakeVertex(1,0,0, 2, 1,0),
                MakeVertex(1,1,0, 2, 1,1),
                MakeVertex(1,1,1, 2, 0,1)
            }
        },

        // -Y -> 4
        {
            0, -1, 0,
            {
                MakeVertex(0,0,1, 4, 0,0),
                MakeVertex(0,0,0, 4, 1,0),
                MakeVertex(1,0,0, 4, 1,1),
                MakeVertex(1,0,1, 4, 0,1)
            }
        },

        // +Y -> 5
        {
            0, 1, 0,
            {
                MakeVertex(0,1,0, 5, 0,0),
                MakeVertex(0,1,1, 5, 1,0),
                MakeVertex(1,1,1, 5, 1,1),
                MakeVertex(1,1,0, 5, 0,1)
            }
        },

        // -Z -> 1
        {
            0, 0, -1,
            {
                MakeVertex(1,0,0, 1, 0,0),
                MakeVertex(0,0,0, 1, 1,0),
                MakeVertex(0,1,0, 1, 1,1),
                MakeVertex(1,1,0, 1, 0,1)
            }
        },

        // +Z -> 3
        {
            0, 0, 1,
            {
                MakeVertex(0,0,1, 3, 0,0),
                MakeVertex(1,0,1, 3, 1,0),
                MakeVertex(1,1,1, 3, 1,1),
                MakeVertex(0,1,1, 3, 0,1)
            }
        }
    };

    for (int z = 0; z < Chunk::SIZE; ++z) {
        for (int y = 0; y < Chunk::SIZE; ++y) {
            for (int x = 0; x < Chunk::SIZE; ++x) {
                const Block& block = chunk.GetBlock(x, y, z);

                if (block.IsAir()) {
                    continue;
                }

                float r = 0.5f;
                float g = 0.5f;
                float b = 0.5f;

                if (block.type == BlockType::Grass) {
                    r = 0.25f;
                    g = 0.75f;
                    b = 0.25f;
                } else if (block.type == BlockType::Stone) {
                    r = 0.55f;
                    g = 0.55f;
                    b = 0.60f;
                } else if (block.type == BlockType::Dirt) {
                    r = 0.45f;
                    g = 0.25f;
                    b = 0.12f;
                }

                const int worldX = offsetX + x;
                const int worldY = offsetY + y;
                const int worldZ = offsetZ + z;

                for (const Face& face : faces) {
                    Block neighbor = world.GetBlock(
                        worldX + face.dx,
                        worldY + face.dy,
                        worldZ + face.dz
                    );

                    if (!neighbor.IsAir()) {
                        continue;
                    }

                    AddFace(
                        mesh,
                        face,
                        static_cast<float>(worldX),
                        static_cast<float>(worldY),
                        static_cast<float>(worldZ),
                        r, g, b
                    );
                }
            }
        }
    }

    return mesh;
}