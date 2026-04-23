#ifndef ENTITY_HPP
#define ENTITY_HPP

#include <memory>
#include <string>
#include <type_traits>
#include <vector>
#include <array>
#include "components/BaseComponent.hpp"

template <class T, class...Args>
concept CanAddComponent = std::is_base_of_v<BaseComponent,T> && std::is_constructible_v<T, Args...>;

class Entity{
    public:
        Entity() = default;
        ~Entity() = default;
        
        template <class T, class...Args> requires CanAddComponent<T, Args...>
        T& addComponent(Args&&... args){
            std::unique_ptr<T> component = std::make_unique<T>(std::forward<Args>(args)...);
            T* ptr = component.get();
            ComponentID id = getTypeComponentID<T>();
            componentArray[id] = ptr;
            componentBitSet.set(id, true);
            components.push_back(std::move(component));
            return *ptr;
        }
        
        template<class T> requires std::is_base_of_v<BaseComponent, T>
        T* getComponent(){
            ComponentID id = getTypeComponentID<T>();
            if (!componentBitSet.test(id)) {
                return nullptr;
            }
            return static_cast<T*>(componentArray[id]);
        }
        
        template<class T> requires std::is_base_of_v<BaseComponent, T>
        bool hasComponent() const{
            return componentBitSet.test(getTypeComponentID<T>());
        }
        
        void destroy(){
            isActive = false;
            
        }
        
        bool isEntityActive() const{
            return isActive;
        }

        void setEntityActive(bool active){
            isActive = active;
        }

        bool isEntityEnabled() const {
            return isEnabled;
        }

        void setEntityEnabled(bool enabled) {
            isEnabled = enabled;
        }

        std::vector<std::unique_ptr<BaseComponent>>& getAllComponents() {
            return components;
        }
        
    private:
        bool isActive = true;
        bool isEnabled = true;
        std::vector<std::unique_ptr<BaseComponent>> components;
        std::array<BaseComponent*, Max_Compentents> componentArray{};
        ComponentBitSet componentBitSet;
};

#endif // ENTITY_HPP


