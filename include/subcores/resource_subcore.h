#pragma once

#include "render/shader.h"
#include "resource/resource_manager.h"
#include "resource/texture_resource.h"
#include "world/block_registry.h"
#include "domcore/subcore.h"

#include <glad/gl.h>

#include <string>
#include <vector>

// Everything needed to draw blocks: shader, block definitions, texture atlas.
struct BlockResources {
    Shader shader;
    BlockRegistry registry;
    ResourceHandle<TextureResource> blockTexture;

    GLint viewLocation = -1;
    GLint projectionLocation = -1;
    GLint textureLocation = -1;
};

// Owns the ResourceManager and loads block shader, registry and atlas.
// Provides: ResourceManager, BlockResources.
class ResourceSubcore final : public gamegg::core::ISubcore {
private:
    ResourceManager resourceManager;
    BlockResources blocks;

    bool shaderInitialized = false;

public:
    std::string GetId() const override { return "resources"; }

    std::vector<std::string> GetDependencies() const override {
        return {"config", "window"};
    }

    bool Run(
        gamegg::core::SubcoreContext& context,
        gamegg::core::ErrorMessage& error
    ) override;

    void Update(const gamegg::core::UpdateContext&) override {}

    void Shutdown(gamegg::core::SubcoreContext& context) noexcept override;
};
