#pragma once

#include <filesystem>
#include <memory>
#include <string>
#include <vector>

#include <SDL.h>
#include <glad/glad.h>

#include "Assert.hpp"
#include "Camera.hpp"
#include "DebugRenderer.hpp"
#include "Manager.hpp"
#include "SceneIO.hpp"
#include "Shader.hpp"
#include "sys/Rendersys.hpp"

class Game {
public:
    Game(int width, int height);
    ~Game();

    bool initialize();
    void runloop();
    void cleanup();

private:
    struct ModelTemplate {
        std::string id;
        std::string path;
    };

    bool initializeWindow();
    bool initializeImGui();
    void initializeBuiltInModels();
    void processEvents(float dt);
    void update(float dt);
    void render();
    void renderImGui();
    void renderHierarchyPanel();
    void renderInspectorPanel();
    void renderScenePanel();
    void renderStatsPanel();
    void renderAssetsPanel();
    void renderDebugOverlays();
    void markSceneDirty();

    void buildFallbackScene();
    bool loadSceneFile(const std::filesystem::path& path);
    bool saveSceneFile(const std::filesystem::path& path);
    void clearScene();

    Entity* createModelEntity(const SceneModelData& data);
    Entity* createParallelLightEntity(const SceneParallelLightData& data);
    Entity* createPointLightEntity(const ScenePointLightData& data);
    Entity* createSpotLightEntity(const SceneSpotLightData& data);

    void createModelFromTemplate(const ModelTemplate& templ);
    void createPointLight();
    void createSpotLight();
    void createSunLight();

    std::string getEntityName(Entity* entity) const;
    bool hasEntity(Entity* entity) const;
    std::filesystem::path getSceneDirectory() const;
    std::filesystem::path resolveScenePath(std::string_view relativeOrAbsolute) const;

    Shader* modelShader = nullptr;
    Shader* debugLineShader = nullptr;
    bool isRunning = false;
    SDL_Window* window = nullptr;
    SDL_GLContext glContext = nullptr;
    int windowWidth;
    int windowHeight;
    Camera camera;
    Rendersys renderSys;
    std::unique_ptr<Manager> manager;
    bool captureMouse = true;
    bool wireframeMode = false;
    bool showStats = true;
    bool showDemoWindow = false;
    bool showSelectionBounds = true;
    Entity* selectedEntity = nullptr;
    std::filesystem::path currentScenePath;
    std::string currentSceneName = "default_scene";
    bool sceneDirty = false;
    char scenePathBuffer[260] = {};
    float lastFrameDt = 0.0f;
    int entityNameCounter = 1;
    RenderStats renderStats {};

    std::vector<ModelTemplate> modelTemplates;
    DebugRenderer debugRenderer;
};
