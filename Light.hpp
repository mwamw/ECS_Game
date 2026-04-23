# pragma once
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
class ParallelLight {
    public:
        glm::vec3 direction;
        glm::vec3 ambient;
        glm::vec3 diffuse;
        glm::vec3 specular;
        ParallelLight(const glm::vec3 &dir, const glm::vec3 &amb, const glm::vec3 &diff, const glm::vec3 &spec)
            : direction(dir), ambient(amb), diffuse(diff), specular(spec) {}
        ~ParallelLight() = default;
};
class SpotLight {
    public:
        glm::vec3 position;
        glm::vec3 direction;
        float cutOff;
        float outerCutOff;
        glm::vec3 ambient;
        glm::vec3 diffuse;
        glm::vec3 specular;
        float constant;
        float linear;
        float quadratic;
        SpotLight(const glm::vec3 &pos, const glm::vec3 &dir, float cut, float outerCut,
                  const glm::vec3 &amb, const glm::vec3 &diff, const glm::vec3 &spec,
                  float cons, float lin, float quad)
            : position(pos), direction(dir), cutOff(cut), outerCutOff(outerCut),
              ambient(amb), diffuse(diff), specular(spec),
              constant(cons), linear(lin), quadratic(quad) {}
        ~SpotLight() = default;
};

class PointLight {
    public:
        glm::vec3 position;
        glm::vec3 ambient;
        glm::vec3 diffuse;
        glm::vec3 specular;
        float constant;
        float linear;
        float quadratic;
        PointLight(const glm::vec3 &pos, const glm::vec3 &amb, const glm::vec3 &diff, const glm::vec3 &spec,
                   float cons, float lin, float quad)
            : position(pos), ambient(amb), diffuse(diff), specular(spec),
              constant(cons), linear(lin), quadratic(quad) {}
        ~PointLight() = default;
};
