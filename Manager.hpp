#pragma once
#include <memory>
#include <type_traits>
#include <vector>
#include "BaseComponent.hpp"
#include "Entity.hpp"
#include <algorithm>
class Manager {
    private:
        std::vector<std::unique_ptr<Entity>> entities;

    public:
        Entity* createEntity(){
            entities.emplace_back(std::make_unique<Entity>());
            return entities.back().get();
        }
        void refresh(){
            entities.erase(std::remove_if(entities.begin(), entities.end(),
                [](const std::unique_ptr<Entity>& entity){
                    return !entity->isEntityActive();
                }), entities.end());
        }
        std::vector<std::unique_ptr<Entity>>& getAllEntities(){
            return entities;
        }
        template<class... TArgs> requires(std::is_base_of_v<BaseComponent, TArgs> && ...)
        std::vector<Entity*> getEntitiesWithComponents(){
            std::vector<Entity*> results;
            for(auto& entity:entities){
                if(entity->isEntityActive() && entity->isEntityEnabled() && (entity->hasComponent<TArgs>() && ...)){
                    results.push_back(entity.get());
                }
            }
            return results;
        }
    };
