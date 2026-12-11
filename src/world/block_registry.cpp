
#include "world/block_registry.h"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <fstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

using json = nlohmann::json;

namespace {

constexpr int TEXTURE_WIDTH = 384;
constexpr int TEXTURE_HEIGHT = 64;
constexpr int TILE_SIZE = 64;
constexpr int TILES_PER_TEXTURE = TEXTURE_WIDTH / TILE_SIZE;

RenderMode ParseRenderMode(const std::string& value) {
    if (value == "none") return RenderMode::None;
    if (value == "opaque") return RenderMode::Opaque;
    if (value == "cutout") return RenderMode::Cutout;
    if (value == "transparent") return RenderMode::Transparent;

    throw std::runtime_error("Unknown render mode: " + value);
}

TextureReference ParseTexture(const json& value) {
    TextureReference texture;

    texture.file = value.at("file").get<std::string>();
    texture.tile = value.at("tile").get<int>();

    if (texture.file.empty()) {
        throw std::runtime_error("Texture file is empty");
    }

    if (texture.tile < 0 || texture.tile >= TILES_PER_TEXTURE) {
        throw std::runtime_error(
            "Texture tile must be between 0 and " +
            std::to_string(TILES_PER_TEXTURE - 1) +
            ": " + texture.file
        );
    }

    return texture;
}

BlockTextures ParseBlockTextures(const json& value) {
    BlockTextures textures;

    textures.nx = ParseTexture(value.at("nx"));
    textures.px = ParseTexture(value.at("px"));
    textures.ny = ParseTexture(value.at("ny"));
    textures.py = ParseTexture(value.at("py"));
    textures.nz = ParseTexture(value.at("nz"));
    textures.pz = ParseTexture(value.at("pz"));

    return textures;
}

BlockDefinition ParseBlock(const json& value) {
    BlockDefinition block;

    const int id = value.at("id").get<int>();

    if (id < 0 || id > 255) {
        throw std::runtime_error(
            "Block ID must be between 0 and 255"
        );
    }

    block.id = static_cast<uint8_t>(id);
    block.name = value.at("name").get<std::string>();

    if (block.name.empty()) {
        throw std::runtime_error("Block name is empty");
    }

    const json& properties = value.at("properties");

    block.properties.solid =
        properties.at("solid").get<bool>();

    block.properties.transparent =
        properties.at("transparent").get<bool>();

    block.properties.replaceable =
        properties.at("replaceable").get<bool>();

    block.renderMode = ParseRenderMode(
        value.at("renderMode").get<std::string>()
    );

    if (block.renderMode != RenderMode::None) {
        block.textures = ParseBlockTextures(
            value.at("textures")
        );
    }

    return block;
}

void AddTextureFile(
    std::vector<std::string>& files,
    const TextureReference& texture
) {
    if (std::find(
        files.begin(),
        files.end(),
        texture.file
    ) == files.end()) {
        files.push_back(texture.file);
    }
}

void CollectBlockTextures(
    std::vector<std::string>& files,
    BlockDefinition& block
) {
    if (block.renderMode == RenderMode::None) {
        return;
    }

    AddTextureFile(files, block.textures.nx);
    AddTextureFile(files, block.textures.px);
    AddTextureFile(files, block.textures.ny);
    AddTextureFile(files, block.textures.py);
    AddTextureFile(files, block.textures.nz);
    AddTextureFile(files, block.textures.pz);
}

void AssignAtlasTile(
    TextureReference& texture,
    const std::vector<std::string>& files
) {
    const auto iterator = std::find(
        files.begin(),
        files.end(),
        texture.file
    );

    if (iterator == files.end()) {
        throw std::runtime_error(
            "Texture file missing from atlas: " + texture.file
        );
    }

    const int fileIndex = static_cast<int>(
        std::distance(files.begin(), iterator)
    );

    texture.atlasTile =
        fileIndex * TILES_PER_TEXTURE + texture.tile;
}

void AssignBlockAtlasTiles(
    BlockDefinition& block,
    const std::vector<std::string>& files
) {
    if (block.renderMode == RenderMode::None) {
        return;
    }

    AssignAtlasTile(block.textures.nx, files);
    AssignAtlasTile(block.textures.px, files);
    AssignAtlasTile(block.textures.ny, files);
    AssignAtlasTile(block.textures.py, files);
    AssignAtlasTile(block.textures.nz, files);
    AssignAtlasTile(block.textures.pz, files);
}

} // namespace

bool BlockRegistry::LoadFromFile(
    const std::string& path,
    std::string& error
) {
    error.clear();

    try {
        std::ifstream file(path);

        if (!file.is_open()) {
            throw std::runtime_error(
                "Cannot open file: " + path
            );
        }

        json root;
        file >> root;

        if (!root.is_object() || !root.contains("blocks")) {
            throw std::runtime_error(
                "Invalid JSON root: expected 'blocks'"
            );
        }

        const json& blocks = root.at("blocks");

        if (!blocks.is_array()) {
            throw std::runtime_error(
                "'blocks' must be an array"
            );
        }

        std::unordered_map<uint8_t, BlockDefinition> loaded;
        std::vector<std::string> loadedTextureFiles;

        for (const json& value : blocks) {
            BlockDefinition block = ParseBlock(value);

            const uint8_t id = block.id;

            auto [iterator, inserted] = loaded.emplace(
                id,
                std::move(block)
            );

            if (!inserted) {
                throw std::runtime_error(
                    "Duplicate block ID: " +
                    std::to_string(id)
                );
            }

            CollectBlockTextures(
                loadedTextureFiles,
                iterator->second
            );
        }

        for (auto& entry : loaded) {
            AssignBlockAtlasTiles(
                entry.second,
                loadedTextureFiles
            );
        }

        definitions.swap(loaded);
        textureFiles.swap(loadedTextureFiles);

        return true;
    }
    catch (const std::exception& exception) {
        error = exception.what();
        return false;
    }
}

const BlockDefinition* BlockRegistry::Get(BlockType type) const {
    const uint8_t id = static_cast<uint8_t>(type);

    auto iterator = definitions.find(id);

    if (iterator == definitions.end()) {
        return nullptr;
    }

    return &iterator->second;
}

bool BlockRegistry::Has(BlockType type) const {
    return Get(type) != nullptr;
}

const std::vector<std::string>&
BlockRegistry::GetTextureFiles() const {
    return textureFiles;
}

int BlockRegistry::GetAtlasWidth() const {
    return static_cast<int>(textureFiles.size()) * TEXTURE_WIDTH;
}

void BlockRegistry::Clear() {
    definitions.clear();
    textureFiles.clear();
}

size_t BlockRegistry::Size() const {
    return definitions.size();
}
