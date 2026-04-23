#pragma once
#include "BaseComponent.hpp"
#include "glm/fwd.hpp"
#include "glm/ext/matrix_transform.hpp"
#include "glm/ext/vector_float3.hpp"
class TransformComponent : public BaseComponent {
    public:
        TransformComponent()=default;
        TransformComponent(const glm::vec3& pos,const glm::vec3& rot,const glm::vec3& scl)
            :position(pos),rotation(rot),scale(scl){}
        TransformComponent(const TransformComponent& other)
            :position(other.position),rotation(other.rotation),scale(other.scale){}
        TransformComponent& operator=(const TransformComponent& other){
            if(this!=&other){
                position=other.position;
                rotation=other.rotation;
                scale=other.scale;
            }
            return *this;
        }
        TransformComponent(TransformComponent&& other) noexcept
            :position(std::move(other.position)),
             rotation(std::move(other.rotation)),
             scale(std::move(other.scale)){}
        TransformComponent& operator=(TransformComponent&& other) noexcept{
            if(this!=&other){
                position=std::move(other.position);
                rotation=std::move(other.rotation);
                scale=std::move(other.scale);
            }
            return *this;
        }
        TransformComponent(glm::vec3&& pos,glm::vec3&& rot,glm::vec3&& scl)
            :position(std::move(pos)),rotation(std::move(rot)),scale(std::move(scl)){}
    
        glm::mat4 getModelMatrix() const{
            glm::mat4 model = glm::mat4(1.0f);
            model = glm::translate(model, position);
            model = glm::rotate(model, glm::radians(rotation.x), glm::vec3(1.0f, 0.0f, 0.0f));
            model = glm::rotate(model, glm::radians(rotation.y), glm::vec3(0.0f, 1.0f, 0.0f));
            model = glm::rotate(model, glm::radians(rotation.z), glm::vec3(0.0f, 0.0f, 1.0f));
            model = glm::scale(model, scale);
            return model;
    }
        glm::vec3 getPosition() const {
            return position;
        }
        void setPosition(const glm::vec3& pos) {
            position = pos;
        }
        glm::vec3 getRotation() const {
            return rotation;
        }
        void setRotation(const glm::vec3& rot) {
            rotation = rot;
        }
        glm::vec3 getScale() const {
            return scale;
        }
        void setScale(const glm::vec3& scl) {
            scale = scl;
        }
    private:
        glm::vec3 position{0.0f,0.0f,0.0f};
        glm::vec3 rotation{0.0f,0.0f,0.0f};
        glm::vec3 scale{1.0f,1.0f,1.0f};
};