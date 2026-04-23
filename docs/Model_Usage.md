# Model 和 Mesh 类使用文档

## 概述

`Model` 和 `Mesh` 类用于加载和渲染 3D 模型文件（如 .obj, .fbx, .gltf 等）。

## 依赖

- **Assimp**: 模型导入库
- **stb_image**: 纹理加载（需要在**一个** .cpp 文件中定义 `STB_IMAGE_IMPLEMENTATION`）
- **GLM**: 数学库
- **GLAD/OpenGL**: 渲染

## CMakeLists.txt 配置

```cmake
# 添加 Assimp
find_package(assimp REQUIRED)
# 或者手动指定路径
# set(ASSIMP_INCLUDE_DIR "path/to/assimp/include")
# set(ASSIMP_LIBRARY "path/to/assimp/lib/assimp.lib")

target_link_libraries(your_target ${ASSIMP_LIBRARIES})
target_include_directories(your_target PRIVATE ${ASSIMP_INCLUDE_DIRS})
```

## 基本用法

### 1. 包含头文件

```cpp
// 只在一个 .cpp 文件中定义这个宏！
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#include "Model.h"
#include "Shader.hpp"
```

### 2. 加载模型

```cpp
// 加载模型（路径可以是相对或绝对路径）
Model myModel("path/to/model.obj");

// 或者启用 Gamma 校正
Model myModel("path/to/model.obj", true);
```

### 3. 渲染模型

```cpp
// 在渲染循环中
shader.Use();

// 设置变换矩阵
glm::mat4 model = glm::mat4(1.0f);
model = glm::translate(model, glm::vec3(0.0f, 0.0f, 0.0f));
model = glm::scale(model, glm::vec3(1.0f, 1.0f, 1.0f));

shader.SetMat4("model", glm::value_ptr(model));
shader.SetMat4("view", glm::value_ptr(view));
shader.SetMat4("projection", glm::value_ptr(projection));

// 绘制模型
myModel.Draw(shader);
```

## 着色器要求

### 顶点着色器

```glsl
#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec2 aTexCoords;

out vec3 FragPos;
out vec3 Normal;
out vec2 TexCoords;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

void main()
{
    FragPos = vec3(model * vec4(aPos, 1.0));
    Normal = mat3(transpose(inverse(model))) * aNormal;
    TexCoords = aTexCoords;
    gl_Position = projection * view * vec4(FragPos, 1.0);
}
```

### 片段着色器

```glsl
#version 330 core
out vec4 FragColor;

in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoords;

// 纹理采样器（命名约定）
uniform sampler2D material.texture_diffuse1;
uniform sampler2D material.texture_specular1;
// 可选
uniform sampler2D material.texture_normal1;
uniform sampler2D material.texture_height1;

void main()
{
    vec3 diffuse = texture(material.texture_diffuse1, TexCoords).rgb;
    FragColor = vec4(diffuse, 1.0);
}
```

## 纹理命名约定

| 类型 | Uniform 名称 |
|------|-------------|
| 漫反射贴图 | `material.texture_diffuse1`, `material.texture_diffuse2`... |
| 高光贴图 | `material.texture_specular1`, `material.texture_specular2`... |
| 法线贴图 | `material.texture_normal1`, `material.texture_normal2`... |
| 高度贴图 | `material.texture_height1`, `material.texture_height2`... |

## 完整示例

```cpp
#include <SDL.h>
#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#include "Shader.hpp"
#include "Camera.hpp"
#include "Model.h"

Camera camera(glm::vec3(0.0f, 0.0f, 3.0f));

int main() {
    // ... SDL/OpenGL 初始化 ...
    
    // 加载着色器
    Shader shader("model.vs", "model.fs");
    
    // 加载模型
    Model backpack("../models/backpack/backpack.obj");
    
    while (running) {
        // 清屏
        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        
        // 设置着色器
        shader.Use();
        
        // 设置矩阵
        glm::mat4 projection = glm::perspective(
            glm::radians(camera.getZoom()), 
            800.0f / 600.0f, 
            0.1f, 100.0f
        );
        glm::mat4 view = camera.getViewMatrix();
        glm::mat4 model = glm::mat4(1.0f);
        model = glm::translate(model, glm::vec3(0.0f, 0.0f, 0.0f));
        model = glm::scale(model, glm::vec3(1.0f, 1.0f, 1.0f));
        
        shader.SetMat4("projection", glm::value_ptr(projection));
        shader.SetMat4("view", glm::value_ptr(view));
        shader.SetMat4("model", glm::value_ptr(model));
        
        // 绘制模型
        backpack.Draw(shader);
        
        // 交换缓冲
        SDL_GL_SwapWindow(window);
    }
    
    return 0;
}
```

## 支持的模型格式

Assimp 支持的常见格式：
- `.obj` - Wavefront OBJ
- `.fbx` - Autodesk FBX
- `.gltf` / `.glb` - glTF 2.0
- `.dae` - Collada
- `.3ds` - 3D Studio Max
- `.blend` - Blender（需要特定版本）

## 常见问题

### 1. 模型太大/太小
```cpp
model = glm::scale(model, glm::vec3(0.01f)); // 缩小 100 倍
```

### 2. 模型位置不对
```cpp
model = glm::translate(model, glm::vec3(0.0f, -1.0f, 0.0f)); // 下移
```

### 3. 纹理路径问题
确保纹理文件和模型文件在同一目录，或者检查 .mtl 文件中的路径。

### 4. 模型全黑
- 检查是否启用了光照
- 检查法线是否正确
- 检查纹理是否加载成功（看控制台输出）

### 5. 模型没有纹理
某些模型可能没有嵌入纹理，需要手动设置材质颜色。

## 类结构

```
Model
├── meshes: vector<Mesh>          // 所有网格
├── textures_loaded: vector<Texture>  // 已加载纹理缓存
├── directory: string             // 模型所在目录
│
├── loadModel()                   // 加载模型文件
├── processNode()                 // 递归处理节点
├── processMesh()                 // 处理单个网格
├── loadMaterialTextures()        // 加载材质纹理
└── TextureFromFile()             // 从文件加载纹理

Mesh
├── vertices: vector<Vertex>      // 顶点数据
├── indices: vector<unsigned int> // 索引数据
├── textures: vector<Texture>     // 纹理列表
│
├── setupMesh()                   // 设置 VAO/VBO/EBO
└── Draw()                        // 绘制网格
```
