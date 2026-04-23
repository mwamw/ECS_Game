#include "SDL_scancode.h"
#include <cmath>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include "SDL_stdinc.h"
#include <imgui.h>
#include "Camera.hpp"
#include "SDL_timer.h"
#include "extern/glm/glm-1.0.2/glm/ext/vector_float3.hpp"
#include "glm/geometric.hpp"
#include "imgui_impl_sdl2.h"
#include "imgui_impl_opengl3.h"
#include "glm/ext/matrix_transform.hpp"
#include "glm/trigonometric.hpp"

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#include <SDL.h>
#include <glad/glad.h>
#include "shader.hpp"
static float mixValue = 0.0f;
static bool around = false;
Camera camera(glm::vec3(0.0f, 0.0f, 3.0f));

void process_event(bool& isRunning, float deltaTime) {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        ImGui_ImplSDL2_ProcessEvent(&event);
        if (event.type == SDL_QUIT) {
            isRunning = false;
        }
        // 鼠标移动
        if (event.type == SDL_MOUSEMOTION && !around) {
            camera.processMouseMovement(event.motion.xrel, -event.motion.yrel);
        }
        // 鼠标滚轮
        if (event.type == SDL_MOUSEWHEEL) {
            camera.processMouseScroll(event.wheel.y);
        }
    }
    const Uint8* state = SDL_GetKeyboardState(NULL);
    // WASD 移动摄像机
    if (state[SDL_SCANCODE_W])
        camera.processKeyboard(0, deltaTime); // Forward
    if (state[SDL_SCANCODE_S])
        camera.processKeyboard(1, deltaTime); // Backward
    if (state[SDL_SCANCODE_A])
        camera.processKeyboard(2, deltaTime); // Left
    if (state[SDL_SCANCODE_D])
        camera.processKeyboard(3, deltaTime); // Right
    
    // Q/E 调整纹理混合值
    if (state[SDL_SCANCODE_Q]) {
        mixValue += 0.1f * deltaTime;
        if (mixValue >= 1.0f)
            mixValue = 1.0f;
    }
    if (state[SDL_SCANCODE_E]) {
        mixValue -= 0.1f * deltaTime;
        if (mixValue <= 0.0f)
            mixValue = 0.0f;
    }
}
void update(float dt) {
    // 更新游戏逻辑的代码可以放在这里
}
unsigned int load_texture(char const* path,int textureUnit=0) {
    int width, height, nrChannels;
    stbi_set_flip_vertically_on_load(true);

    unsigned char* data = stbi_load(path, &width, &height, &nrChannels, 0);
    unsigned int texture;
    glGenTextures(1, &texture);
    glActiveTexture(GL_TEXTURE0 + textureUnit);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    if (data) {
        // 根据通道数选择格式
        GLenum format = GL_RGB;
        if (nrChannels == 4)
            format = GL_RGBA;
        else if (nrChannels == 1)
            format = GL_RED;
        glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);
    } else {
        SDL_Log("Failed to load texture");
    }
    stbi_image_free(data);
    return texture;
}
int main(int argc, char* argv[]) {
    SDL_Init(SDL_INIT_VIDEO);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);   
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    int windowWidth = 800;
    int windowHeight = 600;
    SDL_Window* window = SDL_CreateWindow("SDL2 OpenGL Window", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, windowWidth, windowHeight, SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE);
    SDL_GLContext glContext = SDL_GL_CreateContext(window);
    SDL_SetRelativeMouseMode(SDL_TRUE);
    ImGui::CreateContext();
    ImGui_ImplSDL2_InitForOpenGL(window, glContext);
    ImGui::StyleColorsDark();
    ImGui_ImplOpenGL3_Init("#version 330 core");
    if (!gladLoadGLLoader((GLADloadproc)SDL_GL_GetProcAddress)) {
        SDL_Log("Failed to initialize GLAD");
        return -1;
    }
    glViewport(0, 0, windowWidth, windowHeight);
    glEnable(GL_DEPTH_TEST);
    Shader* shader=new Shader("shaders/texture.vs", "shaders/texture.fs");
    unsigned int VAO,VBO;
    // 每个面独立顶点，共 36 个顶点 (6面 × 2三角形 × 3顶点)
    float vertices[] = {
        // 位置                 颜色              纹理坐标
        // 后面 (Z = -0.5)
        -0.5f, -0.5f, -0.5f,  1.0f, 1.0f, 1.0f,  0.0f, 0.0f,
         0.5f, -0.5f, -0.5f,  1.0f, 1.0f, 1.0f,  1.0f, 0.0f,
         0.5f,  0.5f, -0.5f,  1.0f, 1.0f, 1.0f,  1.0f, 1.0f,
         0.5f,  0.5f, -0.5f,  1.0f, 1.0f, 1.0f,  1.0f, 1.0f,
        -0.5f,  0.5f, -0.5f,  1.0f, 1.0f, 1.0f,  0.0f, 1.0f,
        -0.5f, -0.5f, -0.5f,  1.0f, 1.0f, 1.0f,  0.0f, 0.0f,

        // 前面 (Z = 0.5)
        -0.5f, -0.5f,  0.5f,  1.0f, 1.0f, 1.0f,  0.0f, 0.0f,
         0.5f, -0.5f,  0.5f,  1.0f, 1.0f, 1.0f,  1.0f, 0.0f,
         0.5f,  0.5f,  0.5f,  1.0f, 1.0f, 1.0f,  1.0f, 1.0f,
         0.5f,  0.5f,  0.5f,  1.0f, 1.0f, 1.0f,  1.0f, 1.0f,
        -0.5f,  0.5f,  0.5f,  1.0f, 1.0f, 1.0f,  0.0f, 1.0f,
        -0.5f, -0.5f,  0.5f,  1.0f, 1.0f, 1.0f,  0.0f, 0.0f,

        // 左面 (X = -0.5)
        -0.5f,  0.5f,  0.5f,  1.0f, 1.0f, 1.0f,  1.0f, 1.0f,
        -0.5f,  0.5f, -0.5f,  1.0f, 1.0f, 1.0f,  0.0f, 1.0f,
        -0.5f, -0.5f, -0.5f,  1.0f, 1.0f, 1.0f,  0.0f, 0.0f,
        -0.5f, -0.5f, -0.5f,  1.0f, 1.0f, 1.0f,  0.0f, 0.0f,
        -0.5f, -0.5f,  0.5f,  1.0f, 1.0f, 1.0f,  1.0f, 0.0f,
        -0.5f,  0.5f,  0.5f,  1.0f, 1.0f, 1.0f,  1.0f, 1.0f,

        // 右面 (X = 0.5)
         0.5f,  0.5f,  0.5f,  1.0f, 1.0f, 1.0f,  1.0f, 1.0f,
         0.5f,  0.5f, -0.5f,  1.0f, 1.0f, 1.0f,  0.0f, 1.0f,
         0.5f, -0.5f, -0.5f,  1.0f, 1.0f, 1.0f,  0.0f, 0.0f,
         0.5f, -0.5f, -0.5f,  1.0f, 1.0f, 1.0f,  0.0f, 0.0f,
         0.5f, -0.5f,  0.5f,  1.0f, 1.0f, 1.0f,  1.0f, 0.0f,
         0.5f,  0.5f,  0.5f,  1.0f, 1.0f, 1.0f,  1.0f, 1.0f,

        // 底面 (Y = -0.5)
        -0.5f, -0.5f, -0.5f,  1.0f, 1.0f, 1.0f,  0.0f, 0.0f,
         0.5f, -0.5f, -0.5f,  1.0f, 1.0f, 1.0f,  1.0f, 0.0f,
         0.5f, -0.5f,  0.5f,  1.0f, 1.0f, 1.0f,  1.0f, 1.0f,
         0.5f, -0.5f,  0.5f,  1.0f, 1.0f, 1.0f,  1.0f, 1.0f,
        -0.5f, -0.5f,  0.5f,  1.0f, 1.0f, 1.0f,  0.0f, 1.0f,
        -0.5f, -0.5f, -0.5f,  1.0f, 1.0f, 1.0f,  0.0f, 0.0f,

        // 顶面 (Y = 0.5)
        -0.5f,  0.5f, -0.5f,  1.0f, 1.0f, 1.0f,  0.0f, 0.0f,
         0.5f,  0.5f, -0.5f,  1.0f, 1.0f, 1.0f,  1.0f, 0.0f,
         0.5f,  0.5f,  0.5f,  1.0f, 1.0f, 1.0f,  1.0f, 1.0f,
         0.5f,  0.5f,  0.5f,  1.0f, 1.0f, 1.0f,  1.0f, 1.0f,
        -0.5f,  0.5f,  0.5f,  1.0f, 1.0f, 1.0f,  0.0f, 1.0f,
        -0.5f,  0.5f, -0.5f,  1.0f, 1.0f, 1.0f,  0.0f, 0.0f
    };

    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float)));
    glEnableVertexAttribArray(0);
    glEnableVertexAttribArray(1);
    glEnableVertexAttribArray(2);

        glm::vec3 cubePositions[] = {
    glm::vec3( 0.0f,  0.0f,  0.0f), 
    glm::vec3( 2.0f,  5.0f, -15.0f), 
    glm::vec3(-1.5f, -2.2f, -2.5f),  
    glm::vec3(-3.8f, -2.0f, -12.3f),  
    glm::vec3( 2.4f, -0.4f, -3.5f),  
    glm::vec3(-1.7f,  3.0f, -7.5f),  
    glm::vec3( 1.3f, -2.0f, -2.5f),  
    glm::vec3( 1.5f,  2.0f, -2.5f), 
    glm::vec3( 1.5f,  0.2f, -1.5f), 
    glm::vec3(-1.3f,  1.0f, -1.5f)  
    };
    unsigned int texture1 = load_texture("../source/mali.png",0);
    unsigned int texture2 = load_texture("../source/awesomeface.png",1);
    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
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
            update(frameDelay / 1000.0f);
            dt -= frameDelay;
        }
        // Render
        glClearColor(0.2f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);  // 清屏要在循环外面！
        
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplSDL2_NewFrame();
        ImGui::NewFrame();
        ImGui::Begin("3D Cube Control");
        
        // FOV 控制
        float fov = camera.getZoom();
        if (ImGui::SliderFloat("FOV", &fov, 1.0f, 120.0f)) {
            camera.setZoom(fov);
        }
        ImGui::Text("Use Q/E to adjust texture mix value: %.2f", mixValue);
        
        ImGui::Separator();
        ImGui::Text("Camera Settings (WASD to move, Mouse to look)");
        
        // 摄像机位置
        glm::vec3 pos = camera.getPosition();
        if (ImGui::DragFloat3("Position", &pos.x, 0.1f, -50.0f, 50.0f)) {
            camera.setPosition(pos);
        }
        
        // Yaw 和 Pitch 控制
        float yaw = camera.getYaw();
        float pitch = camera.getPitch();
        if (ImGui::SliderFloat("Yaw (Left/Right)", &yaw, -180.0f, 180.0f)) {
            camera.setYaw(yaw);
        }
        if (ImGui::SliderFloat("Pitch (Up/Down)", &pitch, -89.0f, 89.0f)) {
            camera.setPitch(pitch);
        }
        
        // 显示当前方向向量
        glm::vec3 front = camera.getFront();
        ImGui::Text("Front: (%.2f, %.2f, %.2f)", front.x, front.y, front.z);

        float radius = 10.0f;
        float camX = sin(SDL_GetTicks() / 1000.0f) * radius;
        float camZ = cos(SDL_GetTicks() / 1000.0f) * radius;
        
        // 快捷预设按钮
        ImGui::Separator();
        ImGui::Text("Presets");
        if (ImGui::Button("Reset Camera")) {
            camera.reset();
        }
        ImGui::SameLine();
        if (ImGui::Button("Top View")) {
            camera.setPosition(glm::vec3(0.0f, 10.0f, 0.0f));
            camera.setYaw(-90.0f);
            camera.setPitch(-89.0f);
        }
        ImGui::SameLine();
        if (ImGui::Button("Side View")) {
            camera.setPosition(glm::vec3(10.0f, 0.0f, 0.0f));
            camera.setYaw(-180.0f);
            camera.setPitch(0.0f);
        }
        if (ImGui::Button(around ? "Stop Around" : "Around Object")) {
            around = !around;
        }
        
        glm::vec3 camPos = camera.getPosition();
        ImGui::Text("Camera Position: (%.2f, %.2f, %.2f)", camPos.x, camPos.y, camPos.z);
        ImGui::End();
        shader->Use();
        shader->SetInt("texture1", 0);
        shader->SetInt("texture2", 1);
        shader->SetFloat("mixValue", mixValue);
        
        if (around) {
            camera.setPosition(glm::vec3(camX, 0.0f, camZ));
            // 看向原点
            camera.setYaw(glm::degrees(atan2(-camZ, -camX)));
            camera.setPitch(0.0f);
        }
        
        glm::mat4 view = camera.getViewMatrix();
        shader->SetMat4("view", glm::value_ptr(view));
        
        glm::mat4 projection = glm::perspective(glm::radians(camera.getZoom()), (float)windowWidth / (float)windowHeight, 0.1f, 100.0f);
        shader->SetMat4("projection", glm::value_ptr(projection));

        glBindVertexArray(VAO);
        for (unsigned int i = 0; i < 10; i++) {
            glm::mat4 model = glm::mat4(1.0f);
            model = glm::translate(model, cubePositions[i]);
            float angle = 20.0f * i + SDL_GetTicks() / 1000.0f * 50.0f;  // 每个立方体不同角度
            model = glm::rotate(model, glm::radians(angle), glm::vec3(0.5f, 1.0f, 0.0f));
            shader->SetMat4("model", glm::value_ptr(model));
            glDrawArrays(GL_TRIANGLES, 0, 36);
        }
       glBindVertexArray(0);
        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        SDL_GL_SwapWindow(window);
    }



    SDL_GL_DeleteContext(glContext);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
