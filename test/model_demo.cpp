/**
 * model_demo.cpp - 3D 模型加载演示（带光照）
 * 
 * 功能：
 * - 使用 Assimp 加载 .obj 模型
 * - Phong 光照模型
 * - ImGui 控制面板
 * - WASD 移动摄像机，鼠标控制视角
 * - LSHIFT 切换鼠标捕获
 */
#include "Model.h"
#include "SDL_keycode.h"
#include "SDL_scancode.h"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include "SDL_stdinc.h"
#include <imgui.h>
#include "Camera.hpp"
#include "SDL_timer.h"
#include "imgui_impl_sdl2.h"
#include "imgui_impl_opengl3.h"

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#include <SDL.h>
#include <glad/glad.h>
#include "Shader.hpp"

// Model.h 中不需要重复定义 STB_IMAGE_IMPLEMENTATION
// 所以我们把 Model.h 放在 stb_image.h 后面

// 全局变量
static bool mouseCapture = true;
static bool autoRotate = false;
static float modelScale = 0.1f;
static glm::vec3 modelPosition(0.0f, 0.0f, 0.0f);
static float modelRotationY = 0.0f;

Camera camera(glm::vec3(0.0f, 1.0f, 5.0f));

// 光源参数 - 增强亮度
static glm::vec3 lightPos(0.0f, 5.0f, 5.0f);  // 光源在上方前方
static glm::vec3 lightAmbient(0.4f, 0.4f, 0.4f);  // 环境光（保证阴影处可见）
static glm::vec3 lightDiffuse(0.8f, 0.8f, 0.8f);  // 漫反射（主光源）
static glm::vec3 lightSpecular(0.5f, 0.5f, 0.5f); // 高光

// 材质参数 - 更亮的默认值
static glm::vec3 materialAmbient(1.0f, 1.0f, 1.0f);
static glm::vec3 materialDiffuse(1.0f, 1.0f, 1.0f);
static glm::vec3 materialSpecular(0.3f, 0.3f, 0.3f);  // 降低高光避免过曝
static float materialShininess = 32.0f;

// 是否使用纹理
static bool useTexture = true;

void process_event(bool& isRunning, float deltaTime) {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        ImGui_ImplSDL2_ProcessEvent(&event);
        if (event.type == SDL_QUIT) {
            isRunning = false;
        }
        if (event.type == SDL_KEYDOWN) {
            if (event.key.keysym.sym == SDLK_ESCAPE) {
                isRunning = false;
            }
            // LSHIFT 切换鼠标捕获
            if (event.key.keysym.sym == SDLK_LSHIFT) {
                mouseCapture = !mouseCapture;
                SDL_SetRelativeMouseMode(mouseCapture ? SDL_TRUE : SDL_FALSE);
            }
        }
        // 鼠标移动
        if (event.type == SDL_MOUSEMOTION && mouseCapture && !autoRotate) {
            camera.processMouseMovement(event.motion.xrel, -event.motion.yrel);
        }
        // 鼠标滚轮
        if (event.type == SDL_MOUSEWHEEL) {
            camera.processMouseScroll(event.wheel.y);
        }
    }
    
    const Uint8* state = SDL_GetKeyboardState(NULL);
    if (state[SDL_SCANCODE_W])
        camera.processKeyboard(0, deltaTime);
    if (state[SDL_SCANCODE_S])
        camera.processKeyboard(1, deltaTime);
    if (state[SDL_SCANCODE_A])
        camera.processKeyboard(2, deltaTime);
    if (state[SDL_SCANCODE_D])
        camera.processKeyboard(3, deltaTime);
}

void renderImGui(int windowWidth, int windowHeight) {
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplSDL2_NewFrame();
    ImGui::NewFrame();
    
    ImGui::SetNextWindowPos(ImVec2(0, 0), ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(350, 0), ImGuiCond_Always);
    ImGui::Begin("Model Viewer", nullptr, ImGuiWindowFlags_AlwaysAutoResize);
    
    // === 模型控制 ===
    ImGui::Text("Model Settings");
    ImGui::Separator();
    ImGui::DragFloat3("Position", &modelPosition.x, 0.1f, -10.0f, 10.0f);
    ImGui::SliderFloat("Scale", &modelScale, 0.01f, 10.0f);
    ImGui::SliderFloat("Rotation Y", &modelRotationY, -180.0f, 180.0f);
    ImGui::Checkbox("Auto Rotate", &autoRotate);
    ImGui::Checkbox("Use Texture", &useTexture);
    
    // === 摄像机控制 ===
    ImGui::Separator();
    ImGui::Text("Camera Settings (WASD + Mouse)");
    
    float fov = camera.getZoom();
    if (ImGui::SliderFloat("FOV", &fov, 1.0f, 120.0f)) {
        camera.setZoom(fov);
    }
    
    glm::vec3 pos = camera.getPosition();
    if (ImGui::DragFloat3("Cam Position", &pos.x, 0.1f, -50.0f, 50.0f)) {
        camera.setPosition(pos);
    }
    
    float yaw = camera.getYaw();
    float pitch = camera.getPitch();
    if (ImGui::SliderFloat("Yaw", &yaw, -180.0f, 180.0f)) {
        camera.setYaw(yaw);
    }
    if (ImGui::SliderFloat("Pitch", &pitch, -89.0f, 89.0f)) {
        camera.setPitch(pitch);
    }
    
    if (ImGui::Button("Reset Camera")) {
        camera.setPosition(glm::vec3(0.0f, 1.0f, 5.0f));
        camera.setYaw(-90.0f);
        camera.setPitch(0.0f);
    }
    
    // === 光照控制 ===
    ImGui::Separator();
    ImGui::Text("Light Settings");
    ImGui::DragFloat3("Light Pos", &lightPos.x, 0.1f, -10.0f, 10.0f);
    ImGui::ColorEdit3("Ambient", &lightAmbient.x);
    ImGui::ColorEdit3("Diffuse", &lightDiffuse.x);
    ImGui::ColorEdit3("Specular", &lightSpecular.x);
    
    // === 材质控制 ===
    ImGui::Separator();
    ImGui::Text("Material Settings");
    ImGui::ColorEdit3("Mat Ambient", &materialAmbient.x);
    ImGui::ColorEdit3("Mat Diffuse", &materialDiffuse.x);
    ImGui::ColorEdit3("Mat Specular", &materialSpecular.x);
    ImGui::SliderFloat("Shininess", &materialShininess, 2.0f, 256.0f);
    
    // === 状态提示 ===
    ImGui::Separator();
    ImGui::TextColored(mouseCapture ? ImVec4(1, 0.5, 0, 1) : ImVec4(0, 1, 0, 1),
        mouseCapture ? "LSHIFT: Release mouse" : "LSHIFT: Capture mouse");
    
    ImGui::End();
}

int main(int argc, char* argv[]) {
    // === 初始化 SDL ===
    SDL_Init(SDL_INIT_VIDEO);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    
    int windowWidth = 1400;
    int windowHeight = 900;
    SDL_Window* window = SDL_CreateWindow(
        "Model Viewer - OpenGL",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        windowWidth, windowHeight,
        SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE
    );
    
    SDL_GLContext glContext = SDL_GL_CreateContext(window);
    SDL_SetRelativeMouseMode(SDL_TRUE);
    
    // === 初始化 ImGui ===
    ImGui::CreateContext();
    ImGui_ImplSDL2_InitForOpenGL(window, glContext);
    ImGui::StyleColorsDark();
    ImGui_ImplOpenGL3_Init("#version 330 core");
    
    // === 初始化 GLAD ===
    if (!gladLoadGLLoader((GLADloadproc)SDL_GL_GetProcAddress)) {
        SDL_Log("Failed to initialize GLAD");
        return -1;
    }
    
    glViewport(0, 0, windowWidth, windowHeight);
    glEnable(GL_DEPTH_TEST);
    
    // === 加载 Shader ===
    Shader* modelShader = new Shader("shaders/model/model.vs", "shaders/model/model.fs");
    Shader* lightCubeShader = new Shader("shaders/model/lightcube.vs", "shaders/model/lightcube.fs");
    
    // === 加载模型 ===
    // 可以换成其他模型路径
    SDL_Log("Loading model...");
    Model* ourModel = new Model("../source/model/Male/SKM_DKM_Full.obj");
    // Model* ourModel = new Model("../source/model/Male/SKM_DKM_Full.obj");
    // Model* ourModel = new Model("../source/model/Female/SKM_DKF_Full.obj");
    SDL_Log("Model loaded successfully!");
    
    // === 光源立方体顶点数据 ===
    float lightCubeVertices[] = {
        -0.5f, -0.5f, -0.5f,
         0.5f, -0.5f, -0.5f,
         0.5f,  0.5f, -0.5f,
         0.5f,  0.5f, -0.5f,
        -0.5f,  0.5f, -0.5f,
        -0.5f, -0.5f, -0.5f,

        -0.5f, -0.5f,  0.5f,
         0.5f, -0.5f,  0.5f,
         0.5f,  0.5f,  0.5f,
         0.5f,  0.5f,  0.5f,
        -0.5f,  0.5f,  0.5f,
        -0.5f, -0.5f,  0.5f,

        -0.5f,  0.5f,  0.5f,
        -0.5f,  0.5f, -0.5f,
        -0.5f, -0.5f, -0.5f,
        -0.5f, -0.5f, -0.5f,
        -0.5f, -0.5f,  0.5f,
        -0.5f,  0.5f,  0.5f,

         0.5f,  0.5f,  0.5f,
         0.5f,  0.5f, -0.5f,
         0.5f, -0.5f, -0.5f,
         0.5f, -0.5f, -0.5f,
         0.5f, -0.5f,  0.5f,
         0.5f,  0.5f,  0.5f,

        -0.5f, -0.5f, -0.5f,
         0.5f, -0.5f, -0.5f,
         0.5f, -0.5f,  0.5f,
         0.5f, -0.5f,  0.5f,
        -0.5f, -0.5f,  0.5f,
        -0.5f, -0.5f, -0.5f,

        -0.5f,  0.5f, -0.5f,
         0.5f,  0.5f, -0.5f,
         0.5f,  0.5f,  0.5f,
         0.5f,  0.5f,  0.5f,
        -0.5f,  0.5f,  0.5f,
        -0.5f,  0.5f, -0.5f,
    };
    
    unsigned int lightVAO, lightVBO;
    glGenVertexArrays(1, &lightVAO);
    glGenBuffers(1, &lightVBO);
    glBindVertexArray(lightVAO);
    glBindBuffer(GL_ARRAY_BUFFER, lightVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(lightCubeVertices), lightCubeVertices, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glBindVertexArray(0);
    
    // === 主循环 ===
    bool isRunning = true;
    const float fps = 60.0f;
    const float frameDelay = 1000.0f / fps;
    Uint32 start = SDL_GetTicks();
    float dt = 0.0f;
    
    while (isRunning) {
        Uint32 now = SDL_GetTicks();
        dt += (now - start);
        start = now;
        
        while (dt >= frameDelay) {
            process_event(isRunning, frameDelay / 1000.0f);
            
            // 自动旋转
            if (autoRotate) {
                modelRotationY += 30.0f * (frameDelay / 1000.0f);
                if (modelRotationY > 180.0f) modelRotationY -= 360.0f;
            }
            
            dt -= frameDelay;
        }
        
        // === 渲染 ===
        glClearColor(0.5f, 0.5f, 0.5f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        
        // 渲染 ImGui
        renderImGui(windowWidth, windowHeight);
        
        // 计算矩阵
        glm::mat4 projection = glm::perspective(
            glm::radians(camera.getZoom()),
            (float)windowWidth / (float)windowHeight,
            0.1f, 100.0f
        );
        glm::mat4 view = camera.getViewMatrix();
        
        // === 渲染模型 ===
        modelShader->Use();
        modelShader->SetMat4("projection", glm::value_ptr(projection));
        modelShader->SetMat4("view", glm::value_ptr(view));
        
        // 模型变换
        glm::mat4 model = glm::mat4(1.0f);
        model = glm::translate(model, modelPosition);
        model = glm::rotate(model, glm::radians(modelRotationY), glm::vec3(0.0f, 1.0f, 0.0f));
        model = glm::scale(model, glm::vec3(modelScale));
        modelShader->SetMat4("model", glm::value_ptr(model));
        
        // 设置光照
        modelShader->SetVec3("light.position", lightPos.x, lightPos.y, lightPos.z);
        modelShader->SetVec3("light.ambient", lightAmbient.x, lightAmbient.y, lightAmbient.z);
        modelShader->SetVec3("light.diffuse", lightDiffuse.x, lightDiffuse.y, lightDiffuse.z);
        modelShader->SetVec3("light.specular", lightSpecular.x, lightSpecular.y, lightSpecular.z);
        
        // 设置材质
        modelShader->SetVec3("material.ambient", materialAmbient.x, materialAmbient.y, materialAmbient.z);
        modelShader->SetVec3("material.diffuse", materialDiffuse.x, materialDiffuse.y, materialDiffuse.z);
        modelShader->SetVec3("material.specular", materialSpecular.x, materialSpecular.y, materialSpecular.z);
        modelShader->SetFloat("material.shininess", materialShininess);
        
        // 设置观察者位置
        modelShader->SetVec3("viewPos", camera.getPosition().x, camera.getPosition().y, camera.getPosition().z);
        
        // 是否使用纹理
        modelShader->SetInt("useTexture", useTexture ? 1 : 0);
        
        // 绘制模型
        ourModel->Draw(*modelShader);
        
        // === 渲染光源立方体 ===
        lightCubeShader->Use();
        lightCubeShader->SetMat4("projection", glm::value_ptr(projection));
        lightCubeShader->SetMat4("view", glm::value_ptr(view));
        
        glm::mat4 lightModel = glm::mat4(1.0f);
        lightModel = glm::translate(lightModel, lightPos);
        lightModel = glm::scale(lightModel, glm::vec3(0.2f));
        lightCubeShader->SetMat4("model", glm::value_ptr(lightModel));
        lightCubeShader->SetVec3("lightColor", lightDiffuse.x, lightDiffuse.y, lightDiffuse.z);
        
        glBindVertexArray(lightVAO);
        glDrawArrays(GL_TRIANGLES, 0, 36);
        glBindVertexArray(0);
        
        // 渲染 ImGui
        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        
        SDL_GL_SwapWindow(window);
    }
    
    // === 清理 ===
    delete ourModel;
    delete modelShader;
    delete lightCubeShader;
    glDeleteVertexArrays(1, &lightVAO);
    glDeleteBuffers(1, &lightVBO);
    
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplSDL2_Shutdown();
    ImGui::DestroyContext();
    
    SDL_GL_DeleteContext(glContext);
    SDL_DestroyWindow(window);
    SDL_Quit();
    
    return 0;
}
