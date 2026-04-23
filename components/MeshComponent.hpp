#pragma once
#include "BaseComponent.hpp"
#include "Model.h"
#include "Assert.hpp"
class MeshComponent : public BaseComponent {
    public:
        MeshComponent() = default;
        ~MeshComponent() = default;
        MeshComponent(const std::string& ID)
            : modelID(ID)
        {
            model = AssertManager::GetModel(ID);
            useTexture = true;
        }
        MeshComponent(const std::string& ID, bool useTex)
         : modelID(ID), useTexture(useTex)
        {
            model = AssertManager::GetModel(ID);
        }
        Model* getModel() const {
            return model;
        }
        bool isUseTexture() const {
            return useTexture;
        }
        void setUseTexture(bool value) {
            useTexture = value;
        }
        const std::string& getModelID() const {
            return modelID;
        }
        void setModelID(const std::string& id) {
            modelID = id;
            model = AssertManager::GetModel(id);
        }
    private:
        Model* model = nullptr;
        std::string modelID;
        bool useTexture = true;
};
