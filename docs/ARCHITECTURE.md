# 架构说明

## 总览

该程序是一个小型 3D 运行时示例，主流程如下：

1. `Game::initialize()` 初始化 SDL、OpenGL、ImGui、Shader 和模型注册表。
2. 加载默认场景文件 `scenes/default_scene.json`。
3. 将场景数据转换为 ECS 实体和组件。
4. 主循环中依次执行：
   - 输入处理
   - 运行时更新
   - 主渲染系统
   - 调试覆盖层渲染
   - ImGui 面板渲染

## ECS 层

### Entity

实体本身不包含具体逻辑，负责：

- 持有组件
- 维护 `active` 状态
- 维护 `enabled` 状态

### Components

- `NameComponent`：面板显示名称
- `TransformComponent`：位置、旋转、缩放
- `MeshComponent`：模型引用和贴图开关
- `MaterialComponent`：材质参数
- `LightComponent`：平行光、点光源、聚光灯数据

### Manager

`Manager` 负责：

- 创建实体
- 刷新并回收已销毁实体
- 按组件组合筛选实体

## 渲染层

主渲染路径位于 `sys/Rendersys.hpp`。

主要职责：

- 根据当前相机生成视图矩阵和投影矩阵
- 收集灯光组件并上传 shader 参数
- 遍历可渲染实体
- 应用材质参数
- 执行模型绘制
- 返回渲染统计数据给面板使用

## 场景系统

`SceneIO.hpp` 负责场景读写。

当前支持保存和加载：

- 模型实体
- 平行光
- 点光源
- 聚光灯

`Game` 负责维护场景运行时状态：

- 当前场景路径
- dirty 标记
- 当前选中实体

## 编辑面板

运行时包含多个 ImGui 面板：

- `Hierarchy`：场景实体列表和快速创建入口
- `Inspector`：组件参数编辑
- `Scene`：场景保存、重载、相机和渲染设置
- `Assets`：已注册模型浏览与实例化
- `Stats`：性能与渲染统计

## 调试渲染

`DebugRenderer.hpp` 使用独立的线框 shader 绘制当前选中实体的包围框，用于：

- 标识当前选中对象
- 提供基础调试可视化
- 区分主渲染和调试渲染流程

## 当前限制

- 场景解析器为自实现,没有使用json库
- 资源管理仍偏轻量，主要围绕模型注册展开
