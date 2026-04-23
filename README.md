# OpenGL ECS Engine Demo 使用说明

这是一个基于 `SDL2 + OpenGL + ImGui + Assimp + C++20` 的 3D 场景运行时示例，包含基础 ECS、模型渲染、场景保存加载和运行时调试面板。

## 功能概览
- ![alt text](image.png)
- 单一主程序入口：`Game.exe`
- 轻量 ECS 组织
- 3D 模型加载与渲染
- 运行时编辑面板：
  - `Hierarchy`
  - `Inspector`
  - `Scene`
  - `Assets`
  - `Stats`
- 场景保存与加载
- 材质与灯光参数实时编辑
- 选中实体调试包围框
- 渲染统计信息：FPS、帧时间、Draw Calls、渲染实体数、光源数量

## 技术栈

- `C++20`
- `SDL2`
- `OpenGL 3.3 Core`
- `GLAD`
- `GLM`
- `Assimp`
- `stb_image`
- `ImGui`
- `CMake`

## 构建方法

在仓库根目录执行：

```bash
cmake -S opengl -B opengl/build
cmake --build opengl/build --config Debug
```

构建完成后，主程序位于：

```text
opengl/build/Game.exe
```

## 运行方式

直接运行：

```text
opengl/build/Game.exe
```

程序启动后会自动加载默认场景：

```text
opengl/build/scenes/default_scene.json
```

## 操作说明

- `W A S D`：移动相机
- `鼠标`：旋转视角
- `F1`：捕获 / 释放鼠标
- `Delete`：删除当前选中实体
- `Ctrl + S`：保存当前场景
- `Ctrl + R`：重新加载当前场景

## 面板说明

### Hierarchy

- 显示当前场景中的实体列表
- 可快速创建模型和灯光实体
- 点击实体可切换当前选中对象

### Inspector

- 查看和编辑当前选中实体的组件数据
- 可编辑：
  - 名称
  - 启用状态
  - Transform
  - Material
  - Light

### Scene

- 显示当前场景路径
- 保存和重载场景
- 控制线框模式、统计窗口、调试显示
- 调整相机参数

### Assets

- 浏览已注册模型
- 将模型快速实例化到当前场景

### Stats

- 显示运行时性能和渲染统计
- 显示当前选中实体信息

## 目录说明

- `main.cpp`, `game.*`：程序入口、主循环、面板和场景操作
- `Entity.hpp`, `Manager.hpp`：ECS 容器层
- `components/`：组件定义
- `sys/Rendersys.hpp`：主渲染系统与渲染统计
- `SceneIO.hpp`：场景保存与加载
- `DebugRenderer.hpp`：调试包围框绘制
- `shader/model/`：主模型 shader
- `shader/debug/`：调试线框 shader
- `scenes/default_scene.json`：默认场景

## 场景文件

当前场景文件保存以下内容：

- 模型实体
- 平行光
- 点光源
- 聚光灯
- Transform
- 材质参数
- 启用状态

场景文件由运行时直接读写，格式位于 `SceneIO.hpp` 对应实现中。

## 当前限制

- 场景解析器是轻量自定义实现，不是完整 JSON 库
- 调试包围框基于 Transform 缩放，不是精确 mesh AABB
- 运行时逻辑和编辑器面板仍集中在 `game.cpp`
- 资源系统目前以模型注册和场景使用为主

## 相关文档

- [docs/ARCHITECTURE.md](./docs/ARCHITECTURE.md:1)
