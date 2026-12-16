#ifndef CORE_LIBS_PRX_LIBSCEAGCDRIVER_EXECUTION_INCLUDE_INSTANCEEXTENSIONNEGOTIATION_HPP
#define CORE_LIBS_PRX_LIBSCEAGCDRIVER_EXECUTION_INCLUDE_INSTANCEEXTENSIONNEGOTIATION_HPP

#include <algorithm>
#include <span>
#include <string_view>
#include <vector>

namespace AgcDriver::VulkanInternal {

namespace {

struct InstanceExtensionPlan {
    std::vector<std::string_view> enabled;
    std::vector<std::string_view> unavailableRequired;
    std::vector<std::string_view> unavailableOptional;
    bool enumeratePortability = false;
};

InstanceExtensionPlan PlanInstanceExtensions(std::span<const std::string_view> required, std::span<const std::string_view> optional, std::span<const std::string_view> available, std::string_view portabilityExtension) {
    InstanceExtensionPlan plan;
    const auto supported = [&](std::string_view name) { return std::find(available.begin(), available.end(), name) != available.end(); };
    const auto enable = [&](std::string_view name) {
        if (std::find(plan.enabled.begin(), plan.enabled.end(), name) == plan.enabled.end()) plan.enabled.push_back(name);
    };
    for (const auto name : required) {
        if (supported(name)) enable(name);
        else plan.unavailableRequired.push_back(name);
    }
    for (const auto name : optional) {
        if (supported(name)) enable(name);
        else plan.unavailableOptional.push_back(name);
    }
    plan.enumeratePortability = std::find(plan.enabled.begin(), plan.enabled.end(), portabilityExtension) != plan.enabled.end();
    return plan;
}

}

}

#endif
