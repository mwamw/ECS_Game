#pragma once

#include "BaseComponent.hpp"
#include <string>

class NameComponent : public BaseComponent {
public:
    NameComponent() = default;
    explicit NameComponent(std::string entityName)
        : name(std::move(entityName)) {}

    const std::string& getName() const {
        return name;
    }

    void setName(const std::string& value) {
        name = value;
    }

private:
    std::string name = "Entity";
};
