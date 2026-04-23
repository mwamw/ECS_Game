#ifndef MANAGER_HPP
#define MANAGER_HPP
#include <algorithm>
#include <memory>
#include <vector>
#include "Entity.hpp"
class Manager{
    public:
        Manager() = default;
        ~Manager() = default;
        Entity* createEntity(){
            std::unique_ptr<Entity> entity = std::make_unique<Entity>();
            entities.push_back(std::move(entity));
            return entities.back().get();
        }
        void refresh(){
            entities.erase(std::remove_if(entities.begin(), entities.end(),
                [](const std::unique_ptr<Entity>& entity){
                    // 假设 Entity 有一个 isActive() 方法来判断是否活跃
                    return !entity->isEntityActive(); // 这里可以根据实际需求修改
                }), entities.end());
        }
        std::vector<std::unique_ptr<Entity>>& getAllEntities(){
            return entities;
        }
        template<class... TArgs> requires (std::is_base_of_v<BaseComponent, TArgs> && ...)
        std::vector<Entity*> getEntitiesWithComponents(){
            std::vector<Entity*> result;
            for(auto& entity : entities){
                if((entity->hasComponent<TArgs>() && ...)){
                    result.push_back(entity.get());
                }
            }
            return result;
        }
    private:
        std::vector<std::unique_ptr<Entity>> entities;
};
#endif //