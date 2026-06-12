#pragma once

#include "api/IPostProcessor.h"
#include <memory>
#include <map>
#include <string>
#include <functional>
#include <vector>

namespace ltc {

class PostProcessorRegistry {
public:
    using Factory = std::function<std::unique_ptr<IPostProcessor>()>;

    void registerPost(const std::string& name, Factory factory) {
        registry_[name] = std::move(factory);
    }

    std::unique_ptr<IPostProcessor> create(const std::string& name) const {
        auto it = registry_.find(name);
        if (it == registry_.end()) return nullptr;
        return it->second();
    }

    std::vector<std::string> availableNames() const {
        std::vector<std::string> names;
        for (const auto& [name, _] : registry_) {
            names.push_back(name);
        }
        return names;
    }

    static PostProcessorRegistry& instance() {
        static PostProcessorRegistry reg;
        return reg;
    }

private:
    std::map<std::string, Factory> registry_;
};

} // namespace ltc
