#pragma once

#include "domcore/error_system.h"
#include "domcore/service_registry.h"
#include "domcore/update_context.h"

#include <string>
#include <vector>

namespace gamegg::core {

class SubcoreContext {
public:
    SubcoreContext(ServiceRegistry& services, ErrorSystem& errors) noexcept
        : services_(services), errors_(errors) {}
    ServiceRegistry& Services() noexcept { return services_; }
    const ServiceRegistry& Services() const noexcept { return services_; }
    ErrorSystem& Errors() noexcept { return errors_; }
    const ErrorSystem& Errors() const noexcept { return errors_; }
private:
    ServiceRegistry& services_;
    ErrorSystem& errors_;
};

class ISubcore {
public:
    virtual ~ISubcore() = default;
    virtual std::string GetId() const = 0;
    virtual std::vector<std::string> GetDependencies() const { return {}; }

    // Run is called once at startup. Return false and report details through
    // ErrorMessage (or context.Errors()) if this Subcore cannot start.
    virtual bool Run(SubcoreContext& context, ErrorMessage& error) = 0;
    // Every Subcore receives the same immutable context for a given DomCore tick.
    virtual void Update(const UpdateContext& update) = 0;
    virtual void Shutdown(SubcoreContext& context) noexcept = 0;
};

} // namespace gamegg::core
