#include "resource/resource.h"
#include <string>

Resource::Resource(
    const std::string& id,
    const std::string& path
)
    : id(id),
      path(path)
{
}

const std::string& Resource::GetID() const {
    return id;
}

const std::string& Resource::GetPath() const {
    return path;
}

bool Resource::IsLoaded() const {
    return loaded;
}

void Resource::SetLoaded(bool value) {
    loaded = value;
}