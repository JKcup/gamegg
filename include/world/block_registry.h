
#pragma once

#include "world/block_definition.h"
#include "world/block.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

class BlockRegistry {
private:
    std::unordered_map<uint8_t, BlockDefinition> definitions;

    std::vector<std::string> textureFiles;

public:
    bool LoadFromFile(
        const std::string& path,
        std::string& error
    );

    const BlockDefinition* Get(BlockType type) const;

    bool Has(BlockType type) const;

    const std::vector<std::string>& GetTextureFiles() const;

    int GetAtlasWidth() const;

    void Clear();

    size_t Size() const;
};
