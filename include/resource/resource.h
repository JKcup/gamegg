#pragma once

#include <string>

class Resource {
private:
    std::string id;
    std::string path;

    bool loaded = false;

public:
    Resource(
        const std::string& id,
        const std::string& path
    );

    virtual ~Resource() = default;

    const std::string& GetID() const;
    const std::string& GetPath() const;

    bool IsLoaded() const;

protected:
    void SetLoaded(bool value);
};