#pragma once
#include "BaseComponent.hpp"
#include "Shader.hpp"
#include "../Light.hpp"
#include <glm/glm.hpp>
#include <optional>

enum class LightType {
    None,
    Parallel,
    Point,
    Spot
};

class LightComponent : public BaseComponent {
    public:
        LightType type = LightType::None;

        std::optional<ParallelLight> parallelLight;
        std::optional<PointLight> pointLight;
        std::optional<SpotLight> spotLight;

        LightComponent() = default;

        explicit LightComponent(const ParallelLight& light) : type(LightType::Parallel), parallelLight(light) {}
        explicit LightComponent(const PointLight& light) : type(LightType::Point), pointLight(light) {}
        explicit LightComponent(const SpotLight& light) : type(LightType::Spot), spotLight(light) {}

        ~LightComponent() = default;
};
