
#include "resource/resource_test.h"

#include "resource/resource_manager.h"

#include <iostream>
#include <memory>

// Тестовый ресурс
class TestResource : public Resource {
public:
    TestResource(
        const std::string& id,
        const std::string& path
    )
        : Resource(id, path)
    {
        SetLoaded(true);
    }
};

// Тестовый загрузчик
class TestResourceLoader : public ResourceLoader<TestResource> {
public:
    int loadCount = 0;

    std::shared_ptr<TestResource> Load(
        const std::string& id,
        const std::string& path
    ) override {
        ++loadCount;

        return std::make_shared<TestResource>(id, path);
    }
};

// Проверка результата
static bool Check(bool condition, const char* name) {
    if (condition) {
        std::cout << "[PASS] " << name << '\n';
    } else {
        std::cout << "[FAIL] " << name << '\n';
    }

    return condition;
}

bool RunResourceSystemTests() {
    bool success = true;

    ResourceManager manager;

    auto loader = std::make_shared<TestResourceLoader>();

    manager.RegisterLoader<TestResource>(loader);

    // 1. Первая загрузка
    auto first = manager.Load<TestResource>(
        "test_resource",
        "data/test.resource"
    );

    success &= Check(
        first.IsValid(),
        "Resource loaded"
    );

    success &= Check(
        first->IsLoaded(),
        "Resource is marked as loaded"
    );

    success &= Check(
        loader->loadCount == 1,
        "Loader called once"
    );

    success &= Check(
        manager.GetResourceCount() == 1,
        "Resource stored in manager"
    );

    // 2. Повторная загрузка
    auto second = manager.Load<TestResource>(
        "test_resource",
        "data/test.resource"
    );

    success &= Check(
        second.IsValid(),
        "Second handle is valid"
    );

    success &= Check(
        first.Get() == second.Get(),
        "Cache returns the same resource"
    );

    success &= Check(
        loader->loadCount == 1,
        "Resource was not loaded twice"
    );

    // 3. Проверка количества владельцев
    success &= Check(
        first.UseCount() == 3,
        "Shared ownership works"
    );

    // 4. Unload
    manager.Unload<TestResource>("test_resource");

    success &= Check(
        manager.GetResourceCount() == 0,
        "Unload removes resource from manager"
    );

    success &= Check(
        first.IsValid() && second.IsValid(),
        "Handles survive Unload"
    );

    // 5. Повторная загрузка после Unload
    auto third = manager.Load<TestResource>(
        "test_resource",
        "data/test.resource"
    );

    success &= Check(
        third.IsValid(),
        "Resource can be loaded again"
    );

    success &= Check(
        first.Get() != third.Get(),
        "Reload creates a new resource"
    );

    success &= Check(
        loader->loadCount == 2,
        "Loader called again after Unload"
    );

    // 6. Clear
    manager.Clear();

    success &= Check(
        manager.GetResourceCount() == 0,
        "Clear removes all resources"
    );

    success &= Check(
        first.IsValid() &&
        second.IsValid() &&
        third.IsValid(),
        "Handles survive Clear"
    );

    // 7. Reset
    first.Reset();

    success &= Check(
        !first.IsValid(),
        "Reset invalidates handle"
    );

    second.Reset();
    third.Reset();

    success &= Check(
        !second.IsValid() && !third.IsValid(),
        "All handles can be reset"
    );

    std::cout << "\nResource System tests: "
              << (success ? "PASSED" : "FAILED")
              << '\n';

    return success;
}
