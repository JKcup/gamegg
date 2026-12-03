
#pragma once

#include "resource.h"

#include <memory>
#include <string>

template<typename T>
class ResourceLoader {
public:
    virtual ~ResourceLoader() = default;

    virtual std::shared_ptr<T> Load(
        const std::string& id,
        const std::string& path
    ) = 0;
};
