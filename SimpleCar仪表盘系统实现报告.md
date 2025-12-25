# MuJoCo MPC SimpleCar 仪表盘系统实现报告

## 一、项目概述

### 1.1 项目背景

本项目基于 MuJoCo MPC 框架，在 SimpleCar 场景中实现了完整的车辆仪表盘系统。该系统通过数据提取器从 MuJoCo 仿真数据中提取车辆状态信息，并使用 OpenGL 渲染器在 GUI 窗口中显示实时的仪表盘覆盖层。

### 1.2 实现目标

- **主要目标**：实现包含速度、转速、油量、温度四个关键指标的仪表盘显示系统
- **次要目标**：
  - 实时数据提取与更新
  - 平滑动画过渡效果
  - 响应式布局设计
  - 现代化 HUD 风格界面
  - 控制台数据监控输出

### 1.3 开发环境

- **操作系统**：Ubuntu22.04
- **编译器**：GCC
- **构建工具**：CMake
- **图形库**：OpenGL + GLFW3
- **仿真框架**：MuJoCo + MuJoCo MPC

---

## 二、技术方案

### 2.1 系统架构

#### 系统架构图

```
┌─────────────────────────────────────────────┐
│           MuJoCo Simulation                 │
│  (物理仿真：车辆运动、传感器数据)                │
└──────────────────┬──────────────────────────┘
                   │ mjData
                   ↓
┌─────────────────────────────────────────────┐
│      DashboardDataExtractor                 │
│  (数据提取器：从仿真数据计算仪表参数)             │
└──────────────────┬──────────────────────────┘
                   │ DashboardData
                   ↓
┌─────────────────────────────────────────────┐
│      DashboardRenderer                      │
│  (渲染器：OpenGL 2D HUD绘制)                   │
└──────────────────┬──────────────────────────┘
                   │ OpenGL Commands
                   ↓
┌─────────────────────────────────────────────┐
│         GUI Window (GLFW)                   │
│  (显示窗口：仪表盘覆盖层)                       │
└─────────────────────────────────────────────┘
```

#### 模块划分

1. **数据层** (`dashboard_data.h`)
   - `DashboardData` 结构体：存储所有仪表盘显示数据
   - `DashboardDataExtractor` 类：从 MuJoCo 数据提取和计算仪表参数

2. **渲染层** (`dashboard_render.h/cpp`)
   - `DashboardRenderer` 类：OpenGL 渲染实现
   - 四个仪表面板：速度、转速、油量、温度
   - 七段数码管数字显示
   - 平滑动画系统

3. **集成层** (`simple_car.cc/simulate.cc`)
   - 任务类集成：SimpleCar 任务中更新仪表数据
   - 模拟器集成：在渲染循环中调用仪表盘渲染

---

### 2.2 数据流程

#### 数据流程图

```
MuJoCo仿真数据 (qvel, qpos, qacc, ctrl)
        ↓
提取车辆速度向量 (vx, vy)
        ↓
计算 speed = sqrt(vx² + vy²)
        ↓
计算 speed_kmh = speed * 3.6
        ↓
计算 RPM = (speed / (2πr)) * 60
        ↓
模拟油量消耗 = f(speed, acceleration)
        ↓
计算温度 = f(rpm, motor_effort)
        ↓
DashboardData 结构体更新
        ↓
DashboardRenderer 平滑渲染
```

#### 数据结构设计

```cpp
struct DashboardData {
  // 核心显示数据
  double speed;          // 速度 (m/s)
  double speed_kmh;      // 速度 (km/h)
  double rpm;            // 转速 (RPM)
  double fuel;           // 油量 (%)
  double temperature;    // 温度 (°C)

  // 辅助数据
  double position_x, y, z;
  double velocity_x, y, z;
  double acceleration_x, y, z;
};
```

---

### 2.3 渲染方案

#### 渲染流程

```
1. 保存 OpenGL 状态
   ↓
2. 设置 2D 正交投影
   ↓
3. 禁用深度测试和光照
   ↓
4. 启用混合模式（透明度）
   ↓
5. 渲染四个仪表面板
   - 左上角：速度面板
   - 右上角：转速面板
   - 左下角：油量面板
   - 右下角：温度面板
   ↓
6. 恢复 OpenGL 状态
```

#### OpenGL 使用

- **投影矩阵**：`glOrtho(0, width, 0, height, -1, 1)` - 像素坐标系
- **混合模式**：`glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA)`
- **几何图元**：
  - `GL_QUADS` - 面板背景、进度条、七段数码管段
  - `GL_LINE_LOOP` - 面板边框
  - `GL_LINES` - 标题文字

---

## 三、实现细节
### 3.1 数据获取

#### 关键代码实现

```cpp
void DashboardDataExtractor::update(const mjData* data, DashboardData& dashboard) {
  // 1. 获取速度
  double vx = data->qvel[0];
  double vy = data->qvel[1];
  dashboard.speed = std::sqrt(vx * vx + vy * vy);
  dashboard.speed_kmh = dashboard.speed * 3.6;

  // 2. 计算 RPM
  double wheel_radius = 0.03;
  double rotations_per_sec = dashboard.speed / (2.0 * M_PI * wheel_radius);
  dashboard.rpm = rotations_per_sec * 60.0;
  if (dashboard.rpm > 500) dashboard.rpm = 500;

  // 3. 油量消耗模拟
  static double fuel_level = 100.0;
  double consumption_rate = 0.001;
  double speed_factor = (dashboard.speed > 0) ? dashboard.speed / 2.0 : 0.0;
  double accel_factor = std::fabs(data->qacc[0]) + std::fabs(data->qacc[1]);
  
  fuel_level -= consumption_rate * (1.0 + speed_factor + accel_factor * 0.01);
  if (fuel_level < 10.0) fuel_level = 100.0;
  dashboard.fuel = fuel_level;

  // 4. 温度计算
  double motor_effort = std::fabs(data->ctrl[0]) + std::fabs(data->ctrl[1]);
  double temp_from_rpm = (dashboard.rpm / 500.0) * 40.0;
  double temp_from_load = motor_effort * 30.0;
  dashboard.temperature = 60.0 + temp_from_rpm + temp_from_load;
  if (dashboard.temperature > 120.0) dashboard.temperature = 120.0;
}
```

#### 数据验证

- **速度范围**：0-7 km/h（符合小型车设计）
- **转速范围**：0-500 RPM（基于物理计算）
- **油量范围**：0-100%（动态消耗循环）
- **温度范围**：60-120°C（基于负载计算）

---

### 3.2 仪表盘渲染

#### 3.2.1 四角布局设计

**布局设计理念**：
1. 将屏幕分为四个象限，每个象限放置一个仪表
2. 左上角速度、右上角转速、左下角油量、右下角温度
3. 每个面板尺寸固定为 240×120 像素
4. 面板间距 30 像素，适应不同窗口尺寸

**布局代码**：
```cpp
// 四角布局 - 四个仪表分散在屏幕四个角
// 左上角 - 速度面板
drawSpeedPanel(30, height_ - 30 - 120);

// 右上角 - 转速面板
drawRPMPanel(width_ - 30 - 240, height_ - 30 - 120);

// 左下角 - 油量面板
drawFuelPanel(30, 30);

// 右下角 - 温度面板
drawTemperaturePanel(width_ - 30 - 240, 30);
```

**布局特点**：
- ✓ 信息分散，避免视觉拥挤
- ✓ 驾驶员视角自然（速度左上，转速右上）
- ✓ 固定尺寸，布局稳定
- ✓ 响应式边距，适应窗口缩放

---

#### 3.2.2 速度面板（左上角）

**设计特点**：
- 青色主题（速度感）
- 七段数码管显示速度值
- 水平进度条显示速度比例
- 根据速度动态变色

**实现代码**：
```cpp
void DashboardRenderer::drawSpeedPanel(float x, float y) {
  // 面板背景和边框（青色）
  drawPanel(x, y, 240, 120, 0.0f, 1.0f, 1.0f);

  // 速度值显示
  float speed_value = smoothed_speed_kmh_;
  if (speed_value > 10.0f) speed_value = 10.0f;

  // 颜色根据速度变化
  float color_r, color_g, color_b;
  if (speed_value < 3.3f) {
    color_r = 0.2f; color_g = 1.0f; color_b = 0.3f;  // 绿色
  } else if (speed_value < 6.7f) {
    color_r = 1.0f; color_g = 1.0f; color_b = 0.0f;  // 黄色
  } else {
    color_r = 1.0f; color_g = 0.2f; color_b = 0.2f;  // 红色
  }

  // 七段数码管显示
  drawLargeNumber(x + 20, y + 40, speed_value, 40.0f, color_r, color_g, color_b);

  // 进度条
  drawProgressBar(x + 10, y + 10, 220, 15, speed_value / 10.0f, color_r, color_g, color_b);
}
```

---

#### 3.2.3 转速面板（右上角）

**设计特点**：
- 紫色主题（力量感）
- 七段数码管显示 RPM 值
- 水平进度条显示转速比例
- 红线警告区域（400+ RPM）

**实现代码**：
```cpp
void DashboardRenderer::drawRPMPanel(float x, float y) {
  // 面板背景和边框（紫色）
  drawPanel(x, y, 240, 120, 0.8f, 0.2f, 1.0f);

  // RPM 值显示
  float rpm_value = smoothed_rpm_;
  if (rpm_value > 500.0f) rpm_value = 500.0f;

  // 颜色根据转速变化
  float color_r, color_g, color_b;
  if (rpm_value < 300.0f) {
    color_r = 0.2f; color_g = 1.0f; color_b = 0.8f;  // 青绿色
  } else if (rpm_value < 400.0f) {
    color_r = 1.0f; color_g = 0.8f; color_b = 0.0f;  // 橙色
  } else {
    color_r = 1.0f; color_g = 0.2f; color_b = 0.2f;  // 红色
  }

  // 七段数码管显示
  drawLargeNumber(x + 20, y + 40, rpm_value, 40.0f, color_r, color_g, color_b);

  // 进度条
  drawProgressBar(x + 10, y + 10, 220, 15, rpm_value / 500.0f, color_r, color_g, color_b);
}
```

---

#### 3.2.4 油量面板（左下角）

**设计特点**：
- 黄色主题（能源感）
- 七段数码管显示百分比
- 水平进度条显示油量水平
- 百分号标记

**实现代码**：
```cpp
void DashboardRenderer::drawFuelPanel(float x, float y) {
  // 面板背景和边框（黄色）
  drawPanel(x, y, 240, 100, 1.0f, 0.8f, 0.0f);

  // 油量百分比
  float fuel_percent = smoothed_fuel_;

  // 颜色根据油量变化
  float color_r, color_g, color_b;
  if (fuel_percent > 50.0f) {
    color_r = 0.2f; color_g = 1.0f; color_b = 0.2f;  // 绿色
  } else if (fuel_percent > 20.0f) {
    color_r = 1.0f; color_g = 0.8f; color_b = 0.0f;  // 橙色
  } else {
    color_r = 1.0f; color_g = 0.2f; color_b = 0.2f;  // 红色
  }

  // 显示百分比数字
  drawLargeNumber(x + 20, y + 40, fuel_percent, 30.0f, color_r, color_g, color_b);

  // 百分号
  glColor3f(color_r, color_g, color_b);
  glBegin(GL_LINES);
  glVertex2f(x + 140, y + 40);
  glVertex2f(x + 155, y + 55);
  glVertex2f(x + 140, y + 55);
  glVertex2f(x + 155, y + 40);
  glEnd();

  // 进度条
  drawProgressBar(x + 10, y + 10, 220, 20, fuel_percent / 100.0f, color_r, color_g, color_b);
}
```

---

#### 3.2.5 温度面板（右下角）

**设计特点**：
- 红色主题（热度感）
- 七段数码管显示温度值
- 水平进度条显示温度比例
- 基于 60-120°C 范围

**实现代码**：
```cpp
void DashboardRenderer::drawTemperaturePanel(float x, float y) {
  // 面板背景和边框（红色）
  drawPanel(x, y, 240, 100, 1.0f, 0.3f, 0.3f);

  // 温度值
  float temp_value = smoothed_temperature_;

  // 颜色根据温度变化
  float temp_ratio = (temp_value - 60.0f) / 60.0f;
  float color_r, color_g, color_b;
  if (temp_ratio < 0.5f) {
    color_r = 0.2f; color_g = 1.0f; color_b = 0.6f;  // 青绿色
  } else if (temp_ratio < 0.8f) {
    color_r = 1.0f; color_g = 0.8f; color_b = 0.0f;  // 橙色
  } else {
    color_r = 1.0f; color_g = 0.2f; color_b = 0.2f;  // 红色
  }

  // 显示温度数字
  drawLargeNumber(x + 20, y + 40, temp_value, 30.0f, color_r, color_g, color_b);

  // 进度条
  drawProgressBar(x + 10, y + 10, 220, 20, temp_ratio, color_r, color_g, color_b);
}
```

---

### 3.3 进阶功能

#### 平滑动画算法

**问题**：直接使用仿真数据会导致数值跳动

**解决方案**：指数平滑滤波

```cpp
// 平滑因子
const float SMOOTHING = 0.15f;

// 每帧更新
smoothed_value = smoothed_value * (1.0f - SMOOTHING) + actual_value * SMOOTHING;
```

**效果**：
- ✓ 消除高频抖动
- ✓ 视觉流畅自然
- ✓ 保持响应灵敏

#### 响应式布局

**问题**：不同窗口尺寸的适配

**解决方案**：基于窗口尺寸的绝对定位

```cpp
// 基于窗口尺寸计算面板位置
float left_margin = 30;
float right_margin = 30;
float top_margin = 30;
float bottom_margin = 30;
float panel_width = 240;
float panel_height = 120;

// 左上角面板
drawSpeedPanel(left_margin, height_ - top_margin - panel_height);

// 右上角面板
drawRPMPanel(width_ - right_margin - panel_width, height_ - top_margin - panel_height);
```

#### 七段数码管数字渲染

**问题**：需要显示数字但无字体库

**解决方案**：七段数码管算法

```cpp
// 七段数码管段定义（a,b,c,d,e,f,g）
static const bool segments[10][7] = {
  {1,1,1,1,1,1,0}, // 0
  {0,1,1,0,0,0,0}, // 1
  {1,1,0,1,1,0,1}, // 2
  // ... 其他数字
};

// 绘制数字
void drawSevenSegmentDigit(float x, float y, char digit, float scale, float r, float g, float b) {
  int d = digit - '0';
  // 根据 segments[d] 绘制对应段
}
```

---

## 四、遇到的问题和解决方案

### 问题1：仪表盘数据更新时机

**现象**：
- 仪表盘数据在渲染时才更新，导致显示延迟

**原因分析**：
- 最初在渲染函数中调用数据更新
- 渲染和仿真在不同线程，可能导致时序问题

**解决方法**：
在 SimpleCar 任务的 ModifyScene 函数中更新数据：
```cpp
void SimpleCar::ModifyScene(const mjModel* model, const mjData* data, mjvScene* scene) const {
  UpdateDashboardData(model, data);  // 每帧更新数据
}
```

**效果对比**：
- 优化前：数据更新不及时，显示延迟
- 优化后：数据与仿真同步，实时显示

---

### 问题2：OpenGL 状态管理

**现象**：
- 仪表盘渲染后，3D 场景渲染异常

**原因分析**：
- 2D 渲染修改了投影矩阵、深度测试等状态
- 未正确保存和恢复 OpenGL 状态

**解决方法**：
完整的状态保存和恢复：
```cpp
void render(...) {
  // 保存状态
  glPushAttrib(GL_ALL_ATTRIB_BITS);
  glMatrixMode(GL_PROJECTION);
  glPushMatrix();
  
  // 2D 渲染...
  
  // 恢复状态
  glPopMatrix();
  glMatrixMode(GL_MODELVIEW);
  glPopAttrib();
}
```

---

### 问题3：仪表盘在非 SimpleCar 任务中显示

**现象**：
- 切换到其他任务时仪表盘仍显示

**原因分析**：
- 渲染函数中未检查当前任务类型

**解决方法**：
添加任务类型检查：
```cpp
if (this->dashboard_renderer && this->agent && this->agent->ActiveTask()) {
  mjpc::SimpleCar* simple_car = dynamic_cast<mjpc::SimpleCar*>(this->agent->ActiveTask());
  if (simple_car) {
    const mjpc::DashboardData& dash_data = simple_car->GetDashboardData();
    this->dashboard_renderer->render(dash_data);
  }
}
```

---

## 五、测试与结果

### 5.1 功能测试

#### 测试用例

| 测试项 | 测试方法 | 预期结果 | 实际结果 |
|--------|----------|----------|----------|
| 数据提取 | 运行 test_dashboard.cc | 控制台输出正确数据 | ✅ 通过 |
| 仪表渲染 | 运行 test_dashboard_diagnostic.cc | 控制台输出 HUD 信息 | ✅ 通过 |
| 模拟器集成 | 在 simulate 中加载 SimpleCar | 仪表盘覆盖层显示 | ✅ 通过 |
| 速度显示 | 控制车辆加速 | 速度数值和进度条变化 | ✅ 通过 |
| 转速显示 | 控制车辆加速 | RPM 数值和进度条变化 | ✅ 通过 |
| 油量消耗 | 长时间运行 | 油量逐渐下降 | ✅ 通过 |
| 温度变化 | 高负载运行 | 温度上升 | ✅ 通过 |
| 平滑动画 | 观察数值变化 | 无抖动，平滑过渡 | ✅ 通过 |
| 窗口缩放 | 改变窗口大小 | 布局保持正确 | ✅ 通过 |

#### 测试结果

所有功能测试均通过，仪表盘系统运行稳定可靠。

---

### 5.2 性能测试

#### 长期运行测试

- **测试环境**：1920×1080 窗口
- **测试时长**：5 分钟连续运行
- **测试表现**：
  - 无崩溃或内存泄漏

---

### 5.3 效果展示

#### 布局设计

**四角布局**:
```
屏幕左上角          屏幕右上角
┌─────────────┐    ┌─────────────┐
│   速度面板   │    │   转速面板   │
│             │    │             │
│  0.0 km/h   │    │   0 RPM     │
└─────────────┘    └─────────────┘

屏幕左下角          屏幕右下角
┌─────────────┐    ┌─────────────┐
│   油量面板   │    │   温度面板   │
│             │    │             │
│   100%      │    │   60°C      │
└─────────────┘    └─────────────┘
```

**视觉特点**：
- ✓ 信息层次清晰，驾驶员视角自然
- ✓ 颜色编码直观（青速、紫转、黄油、红温）
- ✓ 七段数码管科技感强
- ✓ HUD 风格半透明覆盖

#### 截图
![alt text](22f6c8193f9933caca06a56f99c04304.jpg)
#### 视频
https://v.douyin.com/hFDsWrKPjkw/ 
---

## 六、总结与展望

### 6.1 学习收获

1. **MuJoCo MPC 框架集成**
   - 掌握了任务类的扩展方法
   - 学会了数据提取和状态监控
   - 理解了渲染循环的集成方式

2. **OpenGL 2D 渲染**
   - 掌握了 HUD 覆盖层渲染技术
   - 学会了状态管理和混合模式
   - 理解了坐标系统转换

3. **实时数据可视化**
   - 学习了平滑动画算法
   - 掌握了响应式布局设计
   - 理解了用户界面设计原则

---

### 6.2 项目亮点

1. **完整的数据链路**
   - 从物理仿真到视觉显示的完整实现
   - 实时数据提取和处理
   - 控制台监控和调试支持

2. **现代化的 HUD 设计**
   - 半透明面板，科技感强
   - 颜色编码，信息直观
   - 七段数码管，复古未来风格

3. **健壮的系统集成**
   - 正确的 OpenGL 状态管理
   - 任务类型检查和条件渲染
   - 异常情况处理和错误恢复

4. **平滑的用户体验**
   - 指数平滑算法消除抖动
   - 响应式布局适应不同窗口
   - 实时性能优化

---

### 6.3 不足之处

1. **视觉效果**
   - 可以增加更多动画效果
   - 支持自定义主题和配色
   - 添加声音反馈和警告

2. **功能扩展**
   - 支持更多车辆参数显示
   - 添加历史数据图表
   - 实现数据记录和回放

---

## 七、参考资料

1. [MuJoCo Documentation](https://mujoco.readthedocs.io/)
2. [MuJoCo MPC GitHub Repository](https://github.com/google-deepmind/mujoco_mpc)
3. [OpenGL Programming Guide](https://www.opengl.org/documentation/)
4. [GLFW Documentation](https://www.glfw.org/documentation.html)
5. [Exponential Smoothing - Wikipedia](https://en.wikipedia.org/wiki/Exponential_smoothing)
6. [Seven-Segment Display - Wikipedia](https://en.wikipedia.org/wiki/Seven-segment_display)
7. [HUD Design Principles](https://en.wikipedia.org/wiki/Head-up_display)