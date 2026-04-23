#pragma once
#include "Model.h"
#include <string>
#include <unordered_map>
#include <vector>

class AssertManager{
    public:
        static Model* GetModel(const std::string& ID){
            auto it = models.find(ID);
            if(it != models.end()){
                return it->second;
            }else{
                return nullptr;
            }
        }
        static void loadModel(const std::string& model_path,const std::string& ID){
            if(models.find(ID) == models.end()){
                Model* model = new Model(model_path.c_str());
                models[ID] = model;
                modelPaths[ID] = model_path;
            }
        }
        static bool HasModel(const std::string& ID){
            return models.find(ID) != models.end();
        }
        static const std::string* GetModelPath(const std::string& ID){
            auto it = modelPaths.find(ID);
            if(it == modelPaths.end()){
                return nullptr;
            }
            return &it->second;
        }
        static const std::unordered_map<std::string, std::string>& GetModelRegistry(){
            return modelPaths;
        }
        static std::vector<std::string> GetModelIDs(){
            std::vector<std::string> ids;
            ids.reserve(modelPaths.size());
            for (const auto& [id, _] : modelPaths) {
                ids.push_back(id);
            }
            return ids;
        }
        ~AssertManager(){
            for(auto& pair : models){
                delete pair.second;
            }
            models.clear();
            modelPaths.clear();
        }
    private:
        static inline std::unordered_map<std::string,Model*> models;
        static inline std::unordered_map<std::string,std::string> modelPaths;
    };
