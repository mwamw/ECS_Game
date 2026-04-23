#pragma once

#include "Basesys.hpp"
#include "Camera.hpp"
#include "Manager.hpp"
#include "Shader.hpp"
#include "components/LightComponent.hpp"
#include "components/MaterialComponent.hpp"
#include "components/MeshComponent.hpp"
#include "components/TransformComponent.hpp"
#include <glm/gtc/type_ptr.hpp>
#include <string>

struct RenderStats {
    int drawCalls = 0;
    int renderedMeshes = 0;
    int activeLights = 0;
};

class Rendersys : public BaseSys {
public:
    RenderStats update(Shader* shader, Camera& camera, Manager& manager, int viewportWidth, int viewportHeight) {
        RenderStats stats {};
        shader->Use();

        const float aspect =
            viewportHeight == 0 ? 1.0f : static_cast<float>(viewportWidth) / static_cast<float>(viewportHeight);
        const glm::mat4 view = camera.getViewMatrix();
        const glm::mat4 projection = glm::perspective(glm::radians(camera.getZoom()), aspect, 0.1f, 100.0f);
        shader->SetMat4("view", glm::value_ptr(view));
        shader->SetMat4("projection", glm::value_ptr(projection));
        shader->SetVec3("viewPos", camera.getPosition());

        auto lightEntities = manager.getEntitiesWithComponents<LightComponent>();
        int pointLightCount = 0;
        int spotLightCount = 0;

        for (auto* entity : lightEntities) {
            auto* lightComp = entity->getComponent<LightComponent>();
            if (!lightComp) {
                continue;
            }

            if (lightComp->type == LightType::Parallel && lightComp->parallelLight.has_value()) {
                auto& pl = lightComp->parallelLight.value();
                const glm::vec3 color = glm::normalize(pl.diffuse + glm::vec3(0.001f));
                const float intensity = glm::length(pl.diffuse) * 2.0f;
                shader->SetVec3("parallelLight.direction", pl.direction);
                shader->SetVec3("parallelLight.color", color);
                shader->SetFloat("parallelLight.intensity", intensity);
                ++stats.activeLights;
            } else if (lightComp->type == LightType::Point && lightComp->pointLight.has_value() && pointLightCount < 4) {
                auto& pl = lightComp->pointLight.value();
                const glm::vec3 color = glm::normalize(pl.diffuse + glm::vec3(0.001f));
                const float intensity = glm::length(pl.diffuse) * 5.0f;
                const std::string base = "pointlight[" + std::to_string(pointLightCount) + "]";
                shader->SetVec3(base + ".position", pl.position);
                shader->SetVec3(base + ".color", color);
                shader->SetFloat(base + ".intensity", intensity);
                shader->SetFloat(base + ".constant", pl.constant);
                shader->SetFloat(base + ".linear", pl.linear);
                shader->SetFloat(base + ".quadratic", pl.quadratic);
                ++pointLightCount;
                ++stats.activeLights;
            } else if (lightComp->type == LightType::Spot && lightComp->spotLight.has_value()) {
                auto& sl = lightComp->spotLight.value();
                const glm::vec3 color = glm::normalize(sl.diffuse + glm::vec3(0.001f));
                const float intensity = glm::length(sl.diffuse) * 5.0f;
                shader->SetVec3("spotLight.position", sl.position);
                shader->SetVec3("spotLight.direction", sl.direction);
                shader->SetVec3("spotLight.color", color);
                shader->SetFloat("spotLight.intensity", intensity);
                shader->SetFloat("spotLight.constant", sl.constant);
                shader->SetFloat("spotLight.linear", sl.linear);
                shader->SetFloat("spotLight.quadratic", sl.quadratic);
                shader->SetFloat("spotLight.cutOff", sl.cutOff);
                shader->SetFloat("spotLight.outerCutOff", sl.outerCutOff);
                ++spotLightCount;
                ++stats.activeLights;
            }
        }

        shader->SetInt("numPointLights", pointLightCount);
        shader->SetInt("numSpotLights", spotLightCount);

        auto meshEntities = manager.getEntitiesWithComponents<MeshComponent, TransformComponent>();
        for (auto* entity : meshEntities) {
            auto* meshComp = entity->getComponent<MeshComponent>();
            auto* transComp = entity->getComponent<TransformComponent>();
            if (!meshComp || !transComp || !meshComp->getModel()) {
                continue;
            }

            if (entity->hasComponent<MaterialComponent>()) {
                entity->getComponent<MaterialComponent>()->setMaterial(shader);
            } else {
                shader->SetVec3("pbrAlbedo", glm::vec3(0.5f));
                shader->SetFloat("pbrMetallic", 0.0f);
                shader->SetFloat("pbrRoughness", 0.5f);
                shader->SetFloat("pbrAO", 1.0f);
            }

            const glm::mat4 model = transComp->getModelMatrix();
            shader->SetMat4("model", glm::value_ptr(model));
            shader->SetInt("useTexture", meshComp->isUseTexture() ? 1 : 0);
            shader->SetInt("uselight", 1);
            meshComp->getModel()->Draw(*shader);
            ++stats.drawCalls;
            ++stats.renderedMeshes;
        }

        return stats;
    }
};
