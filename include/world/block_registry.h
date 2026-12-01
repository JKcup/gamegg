#pragma once

#include "world/block_definition.h"
#include "world/block.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <unordered_map>

class BlockRegistry {
private:
    std::unordered_map<uint8_t, BlockDefinition> definitions;

public:
    bool LoadFromFile(
        const std::string& path,
        std::string& error
    );

    const BlockDefinition* Get(BlockType type) const;

    bool Has(BlockType type) const;

    void Clear();

    size_t Size() const;
};