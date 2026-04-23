#pragma once
#include "BaseComponent.hpp"
#include "Shader.hpp"
#include <glm/glm.hpp>

// PBR 材质组件
class MaterialComponent : public BaseComponent {
public:
    MaterialComponent() = default;
    ~MaterialComponent() = default;

    // PBR 构造函数
    MaterialComponent(const glm::vec3& alb, float metal, float rough, float ambOcc = 1.0f)
        : albedo(alb), metallic(metal), roughness(rough), ao(ambOcc) {}

    // 兼容旧接口的构造函数（会转换为 PBR 参数）
    MaterialComponent(const glm::vec3& amb,
                      const glm::vec3& diff,
                      const glm::vec3& spec,
                      float shin)
        : albedo(diff),
          metallic(glm::length(spec) > 0.5f ? 0.5f : 0.0f),
          roughness(1.0f - glm::clamp(shin / 128.0f, 0.0f, 1.0f)),
          ao(1.0f) {}

    void setMaterial(Shader* shader) {
        shader->SetVec3("pbrAlbedo", albedo.x, albedo.y, albedo.z);
        shader->SetFloat("pbrMetallic", metallic);
        shader->SetFloat("pbrRoughness", roughness);
        shader->SetFloat("pbrAO", ao);
    }

    // PBR Getters
    glm::vec3 getAlbedo() const { return albedo; }
    float getMetallic() const { return metallic; }
    float getRoughness() const { return roughness; }
    float getAO() const { return ao; }

    // PBR Setters
    void setAlbedo(const glm::vec3& alb) { albedo = alb; }
    void setMetallic(float metal) { metallic = glm::clamp(metal, 0.0f, 1.0f); }
    void setRoughness(float rough) { roughness = glm::clamp(rough, 0.01f, 1.0f); }
    void setAO(float ambOcc) { ao = glm::clamp(ambOcc, 0.0f, 1.0f); }

    // 兼容旧接口（映射到 PBR）
    glm::vec3 getAmbient() const { return albedo * ao * 0.03f; }
    glm::vec3 getDiffuse() const { return albedo; }
    glm::vec3 getSpecular() const { return glm::vec3(metallic); }
    float getShininess() const { return (1.0f - roughness) * 128.0f; }

    void setAmbient(const glm::vec3& amb) { /* 忽略，PBR 不使用 */ }
    void setDiffuse(const glm::vec3& diff) { albedo = diff; }
    void setSpecular(const glm::vec3& spec) { metallic = glm::length(spec) > 0.5f ? 0.5f : 0.0f; }
    void setShininess(float shin) { roughness = 1.0f - glm::clamp(shin / 128.0f, 0.0f, 1.0f); }

private:
    glm::vec3 albedo = glm::vec3(0.5f);   // 基础颜色
    float metallic = 0.0f;                 // 金属度 [0,1]
    float roughness = 0.5f;                // 粗糙度 [0.01,1]
    float ao = 1.0f;                       // 环境光遮蔽 [0,1]
};
