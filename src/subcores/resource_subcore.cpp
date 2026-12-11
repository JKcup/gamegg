#include "subcores/resource_subcore.h"

#include "config/config.h"
#include "resource/texture_resource_loader.h"
#include "subcores/app_services.h"
#include "subcores/subcore_utils.h"

#include <iostream>
#include <memory>

using gamegg::core::ErrorCode;
using subcore_utils::Fail;
using subcore_utils::Require;

bool ResourceSubcore::Run(
    gamegg::core::SubcoreContext& context,
    gamegg::core::ErrorMessage& error
) {
    auto* config = Require<Config>(context, error, GetId(), "Config");
    auto* paths = Require<AppPaths>(context, error, GetId(), "AppPaths");

    if (!config || !paths) {
        return false;
    }

    auto textureLoader =
        std::make_shared<TextureResourceLoader>();

    resourceManager.RegisterLoader<TextureResource>(
        textureLoader
    );

    const Config::ResourceSettings& resourceSettings =
        config->GetResources();

    // Shader

    if (!blocks.shader.CreateFromFiles(
        paths->ResolveAssetPath(
            resourceSettings.blockShaderVertex
        ).u8string(),
        paths->ResolveAssetPath(
            resourceSettings.blockShaderFragment
        ).u8string()
    )) {
        return Fail(error, ErrorCode::InitializationFailed, GetId(),
                    "Failed to create shader");
    }

    shaderInitialized = true;

    // Block Registry

    std::string registryError;

    if (!blocks.registry.LoadFromFile(
        paths->ResolveAssetPath(
            resourceSettings.blockRegistry
        ).u8string(),
        registryError
    )) {
        return Fail(error, ErrorCode::InitializationFailed, GetId(),
                    "Block Registry error: " + registryError);
    }

    std::cout << "Registered blocks: "
              << blocks.registry.Size() << '\n';

    const BlockDefinition* stone =
        blocks.registry.Get(BlockType::Stone);

    if (stone) {
        std::cout << "Stone ID: "
                  << static_cast<int>(stone->id) << '\n';

        std::cout << "Stone name: "
                  << stone->name << '\n';

        std::cout << "Stone texture: "
                  << stone->textures.nx.file << '\n';
    }

    // Texture paths

    std::vector<std::string> texturePaths;

    const auto& registryTextureFiles =
        blocks.registry.GetTextureFiles();

    texturePaths.reserve(registryTextureFiles.size());

    for (const std::string& path : registryTextureFiles) {
        texturePaths.push_back(
            paths->ResolveAssetPath(path).u8string()
        );
    }

    // Texture Atlas

    blocks.blockTexture = resourceManager.LoadWith<TextureResource>(
        "blocks",
        [&]() {
            return textureLoader->LoadAtlas(
                "blocks",
                texturePaths
            );
        }
    );

    if (!blocks.blockTexture) {
        return Fail(error, ErrorCode::InitializationFailed, GetId(),
                    "Failed to load block texture resource");
    }

    // Uniform locations

    blocks.shader.Use();

    blocks.viewLocation = glGetUniformLocation(
        blocks.shader.ID,
        "view"
    );

    blocks.projectionLocation = glGetUniformLocation(
        blocks.shader.ID,
        "projection"
    );

    blocks.textureLocation = glGetUniformLocation(
        blocks.shader.ID,
        "blockTexture"
    );

    glUniform1i(blocks.textureLocation, 0);

    context.Services().Provide(resourceManager);
    context.Services().Provide(blocks);

    return true;
}

void ResourceSubcore::Shutdown(
    gamegg::core::SubcoreContext& context
) noexcept {
    context.Services().Remove<BlockResources>();
    context.Services().Remove<ResourceManager>();

    // GPU resources must be destroyed before the OpenGL context.

    if (shaderInitialized) {
        blocks.shader.Destroy();
        shaderInitialized = false;
    }

    // ResourceManager releases its references first.
    // The local handle is then reset before context destruction.

    resourceManager.Clear();
    blocks.blockTexture.Reset();
}
