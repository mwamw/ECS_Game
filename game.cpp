#include "game.hpp"

#include <algorithm>
#include <array>
#include <cstdio>
#include <cstring>
#include <iostream>

#include "Light.hpp"
#include "components/LightComponent.hpp"
#include "components/MaterialComponent.hpp"
#include "components/MeshComponent.hpp"
#include "components/NameComponent.hpp"
#include "components/TransformComponent.hpp"
#include "imgui.h"
#include "imgui_impl_opengl3.h"
#include "imgui_impl_sdl2.h"

namespace {

template <typename T>
bool dragVec3(const char* label, T& value, float speed = 0.1f) {
    return ImGui::DragFloat3(label, &value.x, speed);
}

}  // namespace

Game::Game(int width, int height)
    : windowWidth(width), windowHeight(height), camera(glm::vec3(0.0f, 1.5f, 6.0f)) {}

Game::~Game() {
    cleanup();
}

bool Game::initialize() {
    if (!initializeWindow()) {
        return false;
    }
    if (!initializeImGui()) {
        return false;
    }

    glEnable(GL_DEPTH_TEST);
    glViewport(0, 0, windowWidth, windowHeight);
    SDL_SetRelativeMouseMode(captureMouse ? SDL_TRUE : SDL_FALSE);

    modelShader = new Shader("./shader/model/model.vs", "./shader/model/model.fs");
    debugLineShader = new Shader("./shader/debug/line.vs", "./shader/debug/line.fs");
    manager = std::make_unique<Manager>();
    initializeBuiltInModels();
    debugRenderer.initialize();

    currentScenePath = getSceneDirectory() / "default_scene.json";
    std::snprintf(scenePathBuffer, sizeof(scenePathBuffer), "%s", currentScenePath.string().c_str());
    if (!loadSceneFile(currentScenePath)) {
        buildFallbackScene();
        saveSceneFile(currentScenePath);
    }

    isRunning = true;
    return true;
}

bool Game::initializeWindow() {
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        SDL_Log("Failed to initialize SDL: %s", SDL_GetError());
        return false;
    }

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);

    window = SDL_CreateWindow(
        "OpenGL ECS Engine Demo",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        windowWidth,
        windowHeight,
        SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE);
    if (!window) {
        SDL_Log("Failed to create window: %s", SDL_GetError());
        return false;
    }

    glContext = SDL_GL_CreateContext(window);
    if (!glContext) {
        SDL_Log("Failed to create GL context: %s", SDL_GetError());
        return false;
    }

    if (!gladLoadGLLoader((GLADloadproc)SDL_GL_GetProcAddress)) {
        SDL_Log("Failed to initialize GLAD");
        return false;
    }

    return true;
}

bool Game::initializeImGui() {
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    (void)io;
    ImGui::StyleColorsDark();

    if (!ImGui_ImplSDL2_InitForOpenGL(window, glContext)) {
        return false;
    }
    if (!ImGui_ImplOpenGL3_Init("#version 330")) {
        return false;
    }
    return true;
}

void Game::initializeBuiltInModels() {
    modelTemplates = {
        {"Cube", "../source/model/cube.obj"},
        {"Male", "../source/model/Male/SKM_DKM_Full.obj"},
        {"Female", "../source/model/Female/SKM_DKF_Full.obj"},
    };

    for (const auto& templ : modelTemplates) {
        if (!AssertManager::HasModel(templ.id)) {
            AssertManager::loadModel(templ.path, templ.id);
        }
    }
}

void Game::runloop() {
    const float targetFPS = 60.0f;
    const float frameDelay = 1000.0f / targetFPS;
    Uint32 frameStart = SDL_GetTicks();
    float dtAccumulator = 0.0f;

    while (isRunning) {
        Uint32 frameNow = SDL_GetTicks();
        dtAccumulator += (frameNow - frameStart);
        frameStart = frameNow;

        while (dtAccumulator >= frameDelay) {
            const float dt = frameDelay / 1000.0f;
            processEvents(dt);
            update(dt);
            dtAccumulator -= frameDelay;
            lastFrameDt = dt;
        }

        render();
    }
}

void Game::processEvents(float dt) {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        ImGui_ImplSDL2_ProcessEvent(&event);
        switch (event.type) {
            case SDL_QUIT:
                isRunning = false;
                break;
            case SDL_WINDOWEVENT:
                if (event.window.event == SDL_WINDOWEVENT_RESIZED) {
                    windowWidth = event.window.data1;
                    windowHeight = event.window.data2;
                    glViewport(0, 0, windowWidth, windowHeight);
                }
                break;
            case SDL_MOUSEMOTION:
                if (captureMouse && !ImGui::GetIO().WantCaptureMouse) {
                    camera.processMouseMovement(static_cast<float>(event.motion.xrel), static_cast<float>(-event.motion.yrel));
                }
                break;
            case SDL_MOUSEWHEEL:
                if (!ImGui::GetIO().WantCaptureMouse) {
                    camera.processMouseScroll(static_cast<float>(event.wheel.y));
                }
                break;
            case SDL_KEYDOWN:
                if (event.key.keysym.sym == SDLK_ESCAPE) {
                    isRunning = false;
                }
                if (event.key.keysym.sym == SDLK_F1) {
                    captureMouse = !captureMouse;
                    SDL_SetRelativeMouseMode(captureMouse ? SDL_TRUE : SDL_FALSE);
                }
                if (event.key.keysym.sym == SDLK_DELETE && selectedEntity) {
                    selectedEntity->destroy();
                    selectedEntity = nullptr;
                }
                if ((event.key.keysym.mod & KMOD_CTRL) && event.key.keysym.sym == SDLK_s) {
                    saveSceneFile(currentScenePath);
                }
                if ((event.key.keysym.mod & KMOD_CTRL) && event.key.keysym.sym == SDLK_r) {
                    loadSceneFile(currentScenePath);
                }
                break;
            default:
                break;
        }
    }

    const Uint8* state = SDL_GetKeyboardState(nullptr);
    if (captureMouse && !ImGui::GetIO().WantCaptureKeyboard) {
        if (state[SDL_SCANCODE_W]) camera.processKeyboard(0, dt);
        if (state[SDL_SCANCODE_S]) camera.processKeyboard(1, dt);
        if (state[SDL_SCANCODE_A]) camera.processKeyboard(2, dt);
        if (state[SDL_SCANCODE_D]) camera.processKeyboard(3, dt);
    }
}

void Game::update(float) {
    manager->refresh();

    if (selectedEntity && !hasEntity(selectedEntity)) {
        selectedEntity = nullptr;
    }

    for (auto& entityPtr : manager->getAllEntities()) {
        Entity* entity = entityPtr.get();
        if (!entity->isEntityActive()) {
            continue;
        }
        auto* lightComp = entity->getComponent<LightComponent>();
        auto* transform = entity->getComponent<TransformComponent>();
        if (!lightComp || !transform) {
            continue;
        }

        if (lightComp->type == LightType::Point && lightComp->pointLight.has_value()) {
            lightComp->pointLight->position = transform->getPosition();
        } else if (lightComp->type == LightType::Spot && lightComp->spotLight.has_value()) {
            lightComp->spotLight->position = transform->getPosition();
        }
    }
}

void Game::render() {
    glPolygonMode(GL_FRONT_AND_BACK, wireframeMode ? GL_LINE : GL_FILL);
    glClearColor(0.18f, 0.22f, 0.28f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    renderStats = renderSys.update(modelShader, camera, *manager, windowWidth, windowHeight);
    renderDebugOverlays();
    renderImGui();
    SDL_GL_SwapWindow(window);
}

void Game::renderImGui() {
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplSDL2_NewFrame();
    ImGui::NewFrame();

    if (showDemoWindow) {
        ImGui::ShowDemoWindow(&showDemoWindow);
    }

    renderHierarchyPanel();
    renderInspectorPanel();
    renderScenePanel();
    renderAssetsPanel();
    if (showStats) {
        renderStatsPanel();
    }

    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

void Game::renderHierarchyPanel() {
    ImGui::SetNextWindowPos(ImVec2(12.0f, 12.0f), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(280.0f, 420.0f), ImGuiCond_FirstUseEver);
    if (!ImGui::Begin("Hierarchy")) {
        ImGui::End();
        return;
    }

    if (ImGui::Button("Add Cube")) {
        createModelFromTemplate(modelTemplates[0]);
    }
    ImGui::SameLine();
    if (ImGui::Button("Add Male")) {
        createModelFromTemplate(modelTemplates[1]);
    }
    ImGui::SameLine();
    if (ImGui::Button("Add Light")) {
        createPointLight();
    }

    if (ImGui::Button("Add Sun")) {
        createSunLight();
    }
    ImGui::SameLine();
    if (ImGui::Button("Add Spot")) {
        createSpotLight();
    }

    ImGui::Separator();
    for (auto& entityPtr : manager->getAllEntities()) {
        Entity* entity = entityPtr.get();
        if (!entity->isEntityActive()) {
            continue;
        }

        std::string label = getEntityName(entity);
        if (!entity->isEntityEnabled()) {
            label += " [disabled]";
        }

        if (ImGui::Selectable(label.c_str(), selectedEntity == entity)) {
            selectedEntity = entity;
        }
    }

    ImGui::End();
}

void Game::renderInspectorPanel() {
    ImGui::SetNextWindowPos(ImVec2(static_cast<float>(windowWidth - 360), 12.0f), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(348.0f, 540.0f), ImGuiCond_FirstUseEver);
    if (!ImGui::Begin("Inspector")) {
        ImGui::End();
        return;
    }

    if (!selectedEntity || !hasEntity(selectedEntity)) {
        ImGui::TextDisabled("No entity selected");
        ImGui::End();
        return;
    }

    auto* name = selectedEntity->getComponent<NameComponent>();
    if (name) {
        char buffer[128] = {};
        std::snprintf(buffer, sizeof(buffer), "%s", name->getName().c_str());
        if (ImGui::InputText("Name", buffer, sizeof(buffer))) {
            name->setName(buffer);
            markSceneDirty();
        }
    }

    bool enabled = selectedEntity->isEntityEnabled();
    if (ImGui::Checkbox("Enabled", &enabled)) {
        selectedEntity->setEntityEnabled(enabled);
        markSceneDirty();
    }
    ImGui::SameLine();
    if (ImGui::Button("Delete")) {
        selectedEntity->destroy();
        selectedEntity = nullptr;
        markSceneDirty();
        ImGui::End();
        return;
    }

    if (auto* transform = selectedEntity->getComponent<TransformComponent>()) {
        if (ImGui::CollapsingHeader("Transform", ImGuiTreeNodeFlags_DefaultOpen)) {
            glm::vec3 position = transform->getPosition();
            glm::vec3 rotation = transform->getRotation();
            glm::vec3 scale = transform->getScale();
            if (dragVec3("Position", position)) {
                transform->setPosition(position);
                markSceneDirty();
            }
            if (dragVec3("Rotation", rotation)) {
                transform->setRotation(rotation);
                markSceneDirty();
            }
            if (dragVec3("Scale", scale, 0.05f)) {
                transform->setScale(scale);
                markSceneDirty();
            }
        }
    }

    if (auto* mesh = selectedEntity->getComponent<MeshComponent>()) {
        if (ImGui::CollapsingHeader("Mesh", ImGuiTreeNodeFlags_DefaultOpen)) {
            ImGui::TextWrapped("Model: %s", mesh->getModelID().c_str());
            bool useTexture = mesh->isUseTexture();
            if (ImGui::Checkbox("Use Texture", &useTexture)) {
                mesh->setUseTexture(useTexture);
                markSceneDirty();
            }
        }
    }

    if (auto* material = selectedEntity->getComponent<MaterialComponent>()) {
        if (ImGui::CollapsingHeader("Material", ImGuiTreeNodeFlags_DefaultOpen)) {
            glm::vec3 albedo = material->getAlbedo();
            float metallic = material->getMetallic();
            float roughness = material->getRoughness();
            float ao = material->getAO();
            if (ImGui::ColorEdit3("Albedo", &albedo.x)) {
                material->setAlbedo(albedo);
                markSceneDirty();
            }
            if (ImGui::SliderFloat("Metallic", &metallic, 0.0f, 1.0f)) {
                material->setMetallic(metallic);
                markSceneDirty();
            }
            if (ImGui::SliderFloat("Roughness", &roughness, 0.01f, 1.0f)) {
                material->setRoughness(roughness);
                markSceneDirty();
            }
            if (ImGui::SliderFloat("AO", &ao, 0.0f, 1.0f)) {
                material->setAO(ao);
                markSceneDirty();
            }
        }
    }

    if (auto* light = selectedEntity->getComponent<LightComponent>()) {
        if (ImGui::CollapsingHeader("Light", ImGuiTreeNodeFlags_DefaultOpen)) {
            if (light->type == LightType::Parallel && light->parallelLight.has_value()) {
                auto data = *light->parallelLight;
                if (dragVec3("Direction", data.direction)) {
                    light->parallelLight = data;
                    markSceneDirty();
                }
                if (ImGui::ColorEdit3("Ambient", &data.ambient.x)) {
                    light->parallelLight = data;
                    markSceneDirty();
                }
                if (ImGui::ColorEdit3("Diffuse", &data.diffuse.x)) {
                    light->parallelLight = data;
                    markSceneDirty();
                }
                if (ImGui::ColorEdit3("Specular", &data.specular.x)) {
                    light->parallelLight = data;
                    markSceneDirty();
                }
            } else if (light->type == LightType::Point && light->pointLight.has_value()) {
                auto data = *light->pointLight;
                if (ImGui::ColorEdit3("Ambient", &data.ambient.x)) {
                    light->pointLight = data;
                    markSceneDirty();
                }
                if (ImGui::ColorEdit3("Diffuse", &data.diffuse.x)) {
                    light->pointLight = data;
                    markSceneDirty();
                }
                if (ImGui::ColorEdit3("Specular", &data.specular.x)) {
                    light->pointLight = data;
                    markSceneDirty();
                }
                if (ImGui::SliderFloat("Constant", &data.constant, 0.1f, 2.0f)) {
                    light->pointLight = data;
                    markSceneDirty();
                }
                if (ImGui::SliderFloat("Linear", &data.linear, 0.001f, 0.5f)) {
                    light->pointLight = data;
                    markSceneDirty();
                }
                if (ImGui::SliderFloat("Quadratic", &data.quadratic, 0.001f, 0.5f)) {
                    light->pointLight = data;
                    markSceneDirty();
                }
            } else if (light->type == LightType::Spot && light->spotLight.has_value()) {
                auto data = *light->spotLight;
                if (dragVec3("Direction", data.direction)) {
                    light->spotLight = data;
                    markSceneDirty();
                }
                if (ImGui::ColorEdit3("Ambient", &data.ambient.x)) {
                    light->spotLight = data;
                    markSceneDirty();
                }
                if (ImGui::ColorEdit3("Diffuse", &data.diffuse.x)) {
                    light->spotLight = data;
                    markSceneDirty();
                }
                if (ImGui::ColorEdit3("Specular", &data.specular.x)) {
                    light->spotLight = data;
                    markSceneDirty();
                }
                if (ImGui::SliderFloat("Cut Off", &data.cutOff, 0.1f, 1.0f)) {
                    light->spotLight = data;
                    markSceneDirty();
                }
                if (ImGui::SliderFloat("Outer Cut Off", &data.outerCutOff, 0.1f, 1.0f)) {
                    light->spotLight = data;
                    markSceneDirty();
                }
                if (ImGui::SliderFloat("Constant", &data.constant, 0.1f, 2.0f)) {
                    light->spotLight = data;
                    markSceneDirty();
                }
                if (ImGui::SliderFloat("Linear", &data.linear, 0.001f, 0.5f)) {
                    light->spotLight = data;
                    markSceneDirty();
                }
                if (ImGui::SliderFloat("Quadratic", &data.quadratic, 0.001f, 0.5f)) {
                    light->spotLight = data;
                    markSceneDirty();
                }
            }
        }
    }

    ImGui::End();
}

void Game::renderScenePanel() {
    ImGui::SetNextWindowPos(ImVec2(12.0f, 444.0f), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(280.0f, 220.0f), ImGuiCond_FirstUseEver);
    if (!ImGui::Begin("Scene")) {
        ImGui::End();
        return;
    }

    std::string pathString = currentScenePath.string();
    ImGui::TextWrapped("Scene: %s%s", pathString.c_str(), sceneDirty ? " *" : "");
    ImGui::InputText("Scene Path", scenePathBuffer, sizeof(scenePathBuffer));
    if (ImGui::Button("Save Scene")) {
        saveSceneFile(resolveScenePath(scenePathBuffer));
    }
    ImGui::SameLine();
    if (ImGui::Button("Reload Scene")) {
        loadSceneFile(resolveScenePath(scenePathBuffer));
    }

    if (ImGui::Button("Reset Camera")) {
        camera.reset();
        camera.setPosition(glm::vec3(0.0f, 1.5f, 6.0f));
    }
    ImGui::SameLine();
    if (ImGui::Button(captureMouse ? "Release Mouse" : "Capture Mouse")) {
        captureMouse = !captureMouse;
        SDL_SetRelativeMouseMode(captureMouse ? SDL_TRUE : SDL_FALSE);
    }

    ImGui::Checkbox("Wireframe", &wireframeMode);
    ImGui::Checkbox("Show Stats Window", &showStats);
    ImGui::Checkbox("ImGui Demo", &showDemoWindow);
    ImGui::Checkbox("Selection Bounds", &showSelectionBounds);

    float fov = camera.getZoom();
    if (ImGui::SliderFloat("Camera FOV", &fov, 20.0f, 90.0f)) {
        camera.setZoom(fov);
    }
    glm::vec3 camPos = camera.getPosition();
    if (dragVec3("Camera Pos", camPos, 0.1f)) {
        camera.setPosition(camPos);
    }

    ImGui::End();
}

void Game::renderStatsPanel() {
    ImGui::SetNextWindowPos(ImVec2(static_cast<float>(windowWidth - 360), 560.0f), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(348.0f, 180.0f), ImGuiCond_FirstUseEver);
    if (!ImGui::Begin("Stats", &showStats)) {
        ImGui::End();
        return;
    }

    ImGui::Text("FPS: %.1f", ImGui::GetIO().Framerate);
    ImGui::Text("Frame Time: %.3f ms", lastFrameDt * 1000.0f);
    ImGui::Text("Entity Count: %d", static_cast<int>(manager->getAllEntities().size()));
    ImGui::Text("Loaded Models: %d", static_cast<int>(AssertManager::GetModelRegistry().size()));
    ImGui::Text("Draw Calls: %d", renderStats.drawCalls);
    ImGui::Text("Rendered Meshes: %d", renderStats.renderedMeshes);
    ImGui::Text("Active Lights: %d", renderStats.activeLights);
    ImGui::Text("Mouse: %s", captureMouse ? "Captured" : "Released");
    ImGui::Text("Render Mode: %s", wireframeMode ? "Wireframe" : "Lit");
    if (selectedEntity) {
        ImGui::Text("Selected: %s", getEntityName(selectedEntity).c_str());
    }
    ImGui::Separator();
    ImGui::TextWrapped("Controls: WASD move, mouse look, F1 capture toggle, Ctrl+S save, Ctrl+R reload.");

    ImGui::End();
}

void Game::renderAssetsPanel() {
    ImGui::SetNextWindowPos(ImVec2(306.0f, 12.0f), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(260.0f, 280.0f), ImGuiCond_FirstUseEver);
    if (!ImGui::Begin("Assets")) {
        ImGui::End();
        return;
    }

    for (const auto& id : AssertManager::GetModelIDs()) {
        const std::string* path = AssertManager::GetModelPath(id);
        ImGui::SeparatorText(id.c_str());
        ImGui::TextWrapped("%s", path ? path->c_str() : "<unknown>");
        if (ImGui::Button(("Spawn##" + id).c_str())) {
            auto it = std::find_if(
                modelTemplates.begin(),
                modelTemplates.end(),
                [&](const ModelTemplate& templ) { return templ.id == id; });
            if (it != modelTemplates.end()) {
                createModelFromTemplate(*it);
            } else if (path) {
                createModelEntity(SceneModelData{
                    .name = id + " " + std::to_string(entityNameCounter++),
                    .active = true,
                    .modelID = id,
                    .modelPath = *path,
                    .useTexture = true,
                    .position = glm::vec3(0.0f, -1.0f, 0.0f),
                    .rotation = glm::vec3(0.0f),
                    .scale = glm::vec3(1.0f),
                    .albedo = glm::vec3(0.7f),
                    .metallic = 0.0f,
                    .roughness = 0.5f,
                    .ao = 1.0f});
            }
            markSceneDirty();
        }
    }

    ImGui::End();
}

void Game::renderDebugOverlays() {
    if (!showSelectionBounds || !selectedEntity || !hasEntity(selectedEntity)) {
        return;
    }

    auto* transform = selectedEntity->getComponent<TransformComponent>();
    if (!transform || !debugLineShader) {
        return;
    }

    const glm::mat4 view = camera.getViewMatrix();
    const glm::mat4 projection =
        glm::perspective(glm::radians(camera.getZoom()),
                         windowHeight == 0 ? 1.0f : static_cast<float>(windowWidth) / static_cast<float>(windowHeight),
                         0.1f,
                         100.0f);
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    debugRenderer.renderBox(*debugLineShader, *transform, view, projection, glm::vec3(0.98f, 0.78f, 0.18f));
    glPolygonMode(GL_FRONT_AND_BACK, wireframeMode ? GL_LINE : GL_FILL);
}

void Game::clearScene() {
    selectedEntity = nullptr;
    manager = std::make_unique<Manager>();
}

bool Game::loadSceneFile(const std::filesystem::path& path) {
    auto data = scene_io::loadScene(path);
    if (!data) {
        return false;
    }

    clearScene();
    for (const auto& model : data->models) {
        createModelEntity(model);
    }
    for (const auto& light : data->parallelLights) {
        createParallelLightEntity(light);
    }
    for (const auto& light : data->pointLights) {
        createPointLightEntity(light);
    }
    for (const auto& light : data->spotLights) {
        createSpotLightEntity(light);
    }
    currentScenePath = path;
    currentSceneName = path.stem().string();
    sceneDirty = false;
    std::snprintf(scenePathBuffer, sizeof(scenePathBuffer), "%s", currentScenePath.string().c_str());
    return true;
}

bool Game::saveSceneFile(const std::filesystem::path& path) {
    SceneFileData data;
    for (auto& entityPtr : manager->getAllEntities()) {
        Entity* entity = entityPtr.get();
        if (!entity->isEntityActive()) {
            continue;
        }

        const std::string name = getEntityName(entity);
        const bool enabled = entity->isEntityEnabled();

        if (auto* mesh = entity->getComponent<MeshComponent>()) {
            SceneModelData modelData;
            modelData.name = name;
            modelData.active = enabled;
            modelData.modelID = mesh->getModelID();
            if (const std::string* pathRef = AssertManager::GetModelPath(mesh->getModelID())) {
                modelData.modelPath = *pathRef;
            }
            modelData.useTexture = mesh->isUseTexture();
            if (auto* transform = entity->getComponent<TransformComponent>()) {
                modelData.position = transform->getPosition();
                modelData.rotation = transform->getRotation();
                modelData.scale = transform->getScale();
            }
            if (auto* material = entity->getComponent<MaterialComponent>()) {
                modelData.albedo = material->getAlbedo();
                modelData.metallic = material->getMetallic();
                modelData.roughness = material->getRoughness();
                modelData.ao = material->getAO();
            }
            if (!modelData.modelPath.empty()) {
                data.models.push_back(modelData);
            }
        }

        if (auto* light = entity->getComponent<LightComponent>()) {
            if (light->type == LightType::Parallel && light->parallelLight.has_value()) {
                auto& source = light->parallelLight.value();
                data.parallelLights.push_back({name, enabled, source.direction, source.ambient, source.diffuse, source.specular});
            } else if (light->type == LightType::Point && light->pointLight.has_value()) {
                auto& source = light->pointLight.value();
                data.pointLights.push_back({
                    name,
                    enabled,
                    source.position,
                    source.ambient,
                    source.diffuse,
                    source.specular,
                    source.constant,
                    source.linear,
                    source.quadratic,
                });
            } else if (light->type == LightType::Spot && light->spotLight.has_value()) {
                auto& source = light->spotLight.value();
                data.spotLights.push_back({
                    name,
                    enabled,
                    source.position,
                    source.direction,
                    source.ambient,
                    source.diffuse,
                    source.specular,
                    source.cutOff,
                    source.outerCutOff,
                    source.constant,
                    source.linear,
                    source.quadratic,
                });
            }
        }
    }

    currentScenePath = path;
    currentSceneName = path.stem().string();
    const bool saved = scene_io::saveScene(data, path);
    if (saved) {
        sceneDirty = false;
        std::snprintf(scenePathBuffer, sizeof(scenePathBuffer), "%s", currentScenePath.string().c_str());
    }
    return saved;
}

void Game::buildFallbackScene() {
    clearScene();

    SceneModelData floor;
    floor.name = "Ground";
    floor.modelID = "Cube";
    floor.modelPath = "../source/model/cube.obj";
    floor.position = glm::vec3(0.0f, -1.5f, 0.0f);
    floor.scale = glm::vec3(8.0f, 0.2f, 8.0f);
    floor.albedo = glm::vec3(0.45f, 0.45f, 0.5f);
    floor.roughness = 0.9f;
    createModelEntity(floor);

    SceneModelData hero;
    hero.name = "Hero";
    hero.modelID = "Male";
    hero.modelPath = "../source/model/Male/SKM_DKM_Full.obj";
    hero.position = glm::vec3(-1.8f, -1.5f, 0.0f);
    hero.scale = glm::vec3(0.1f);
    hero.albedo = glm::vec3(0.8f, 0.82f, 0.88f);
    hero.roughness = 0.35f;
    createModelEntity(hero);

    SceneModelData prop;
    prop.name = "Prop";
    prop.modelID = "Female";
    prop.modelPath = "../source/model/Female/SKM_DKF_Full.obj";
    prop.position = glm::vec3(1.7f, -1.5f, 0.2f);
    prop.scale = glm::vec3(0.1f);
    prop.albedo = glm::vec3(0.9f, 0.72f, 0.72f);
    prop.roughness = 0.45f;
    createModelEntity(prop);

    createSunLight();
    createPointLight();
}

Entity* Game::createModelEntity(const SceneModelData& data) {
    if (!AssertManager::HasModel(data.modelID)) {
        AssertManager::loadModel(data.modelPath, data.modelID);
    }

    Entity* entity = manager->createEntity();
    entity->addComponent<NameComponent>(data.name.empty() ? "Model" : data.name);
    entity->addComponent<TransformComponent>(data.position, data.rotation, data.scale);
    entity->addComponent<MeshComponent>(data.modelID, data.useTexture);
    entity->addComponent<MaterialComponent>(data.albedo, data.metallic, data.roughness, data.ao);
    entity->setEntityEnabled(data.active);
    return entity;
}

Entity* Game::createParallelLightEntity(const SceneParallelLightData& data) {
    Entity* entity = manager->createEntity();
    entity->addComponent<NameComponent>(data.name.empty() ? "Directional Light" : data.name);
    entity->addComponent<LightComponent>(ParallelLight(data.direction, data.ambient, data.diffuse, data.specular));
    entity->setEntityEnabled(data.active);
    return entity;
}

Entity* Game::createPointLightEntity(const ScenePointLightData& data) {
    Entity* entity = manager->createEntity();
    entity->addComponent<NameComponent>(data.name.empty() ? "Point Light" : data.name);
    entity->addComponent<TransformComponent>(data.position, glm::vec3(0.0f), glm::vec3(0.15f));
    entity->addComponent<LightComponent>(PointLight(
        data.position, data.ambient, data.diffuse, data.specular, data.constant, data.linear, data.quadratic));
    entity->setEntityEnabled(data.active);
    return entity;
}

Entity* Game::createSpotLightEntity(const SceneSpotLightData& data) {
    Entity* entity = manager->createEntity();
    entity->addComponent<NameComponent>(data.name.empty() ? "Spot Light" : data.name);
    entity->addComponent<TransformComponent>(data.position, glm::vec3(0.0f), glm::vec3(0.15f));
    entity->addComponent<LightComponent>(SpotLight(
        data.position,
        data.direction,
        data.cutOff,
        data.outerCutOff,
        data.ambient,
        data.diffuse,
        data.specular,
        data.constant,
        data.linear,
        data.quadratic));
    entity->setEntityEnabled(data.active);
    return entity;
}

void Game::createModelFromTemplate(const ModelTemplate& templ) {
    SceneModelData data;
    data.name = templ.id + " " + std::to_string(entityNameCounter++);
    data.modelID = templ.id;
    data.modelPath = templ.path;
    data.position = glm::vec3(0.0f, -1.0f, 0.0f);
    data.scale = templ.id == "Cube" ? glm::vec3(1.0f) : glm::vec3(0.1f);
    createModelEntity(data);
    markSceneDirty();
}

void Game::createPointLight() {
    ScenePointLightData data;
    data.name = "Point Light " + std::to_string(entityNameCounter++);
    data.position = camera.getPosition() + camera.getFront() * 2.0f + glm::vec3(0.0f, 1.0f, 0.0f);
    createPointLightEntity(data);
    markSceneDirty();
}

void Game::createSpotLight() {
    SceneSpotLightData data;
    data.name = "Spot Light " + std::to_string(entityNameCounter++);
    data.position = camera.getPosition();
    data.direction = camera.getFront();
    createSpotLightEntity(data);
    markSceneDirty();
}

void Game::createSunLight() {
    SceneParallelLightData data;
    data.name = "Sun Light " + std::to_string(entityNameCounter++);
    createParallelLightEntity(data);
    markSceneDirty();
}

std::string Game::getEntityName(Entity* entity) const {
    if (auto* name = entity->getComponent<NameComponent>()) {
        return name->getName();
    }
    return "Entity";
}

bool Game::hasEntity(Entity* entity) const {
    return std::any_of(
        manager->getAllEntities().begin(),
        manager->getAllEntities().end(),
        [entity](const std::unique_ptr<Entity>& item) { return item.get() == entity && item->isEntityActive(); });
}

std::filesystem::path Game::getSceneDirectory() const {
    const auto cwd = std::filesystem::current_path();
    const std::array<std::filesystem::path, 3> candidates = {
        cwd / "scenes",
        cwd / "../scenes",
        cwd / "../../scenes",
    };

    for (const auto& path : candidates) {
        if (std::filesystem::exists(path)) {
            return path;
        }
    }
    return cwd / "scenes";
}

std::filesystem::path Game::resolveScenePath(std::string_view relativeOrAbsolute) const {
    std::filesystem::path path(relativeOrAbsolute);
    if (path.empty()) {
        return currentScenePath;
    }
    if (path.is_relative()) {
        return getSceneDirectory() / path;
    }
    return path;
}

void Game::markSceneDirty() {
    sceneDirty = true;
}

void Game::cleanup() {
    isRunning = false;
    selectedEntity = nullptr;
    manager.reset();

    if (modelShader) {
        delete modelShader;
        modelShader = nullptr;
    }
    if (debugLineShader) {
        delete debugLineShader;
        debugLineShader = nullptr;
    }
    debugRenderer.cleanup();

    if (ImGui::GetCurrentContext()) {
        ImGui_ImplOpenGL3_Shutdown();
        ImGui_ImplSDL2_Shutdown();
        ImGui::DestroyContext();
    }

    if (glContext) {
        SDL_GL_DeleteContext(glContext);
        glContext = nullptr;
    }
    if (window) {
        SDL_DestroyWindow(window);
        window = nullptr;
    }
    SDL_Quit();
}
