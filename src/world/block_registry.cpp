#include "world/block_registry.h"

#include <nlohmann/json.hpp>

#include <fstream>
#include <stdexcept>
#include <string>
#include <utility>

using json = nlohmann::json;

namespace {

RenderMode ParseRenderMode(const std::string& value) {
    if (value == "none") {
        return RenderMode::None;
    }

    if (value == "opaque") {
        return RenderMode::Opaque;
    }

    if (value == "cutout") {
        return RenderMode::Cutout;
    }

    if (value == "transparent") {
        return RenderMode::Transparent;
    }

    throw std::runtime_error(
        "Unknown render mode: " + value
    );
}

TextureReference ParseTexture(const json& value) {
    TextureReference texture;

    texture.file = value.at("file").get<std::string>();
    texture.tile = value.at("tile").get<int>();

    if (texture.file.empty()) {
        throw std::runtime_error("Texture file is empty");
    }

    if (texture.tile < 0) {
        throw std::runtime_error("Texture tile cannot be negative");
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

        for (const json& value : blocks) {
            BlockDefinition block = ParseBlock(value);

            auto [iterator, inserted] = loaded.emplace(
                block.id,
                std::move(block)
            );

            if (!inserted) {
                throw std::runtime_error(
                    "Duplicate block ID: " +
                    std::to_string(iterator->first)
                );
            }
        }

        // Заменяем текущие определения только
        // если весь JSON успешно загружен.
        definitions.swap(loaded);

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

void BlockRegistry::Clear() {
    definitions.clear();
}

size_t BlockRegistry::Size() const {
    return definitions.size();
}