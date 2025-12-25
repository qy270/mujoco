# MuJoCo MPC SimpleCar 仪表盘系统
## 项目信息

- **学号**: 232011114
- **姓名**: 漆越
- **班级**: 计科2303
## 项目概述

本项目在 MuJoCo MPC 框架的 SimpleCar 场景中实现了完整的 2D 车辆仪表盘系统。使用 OpenGL 绘制赛车HUD风格的仪表盘，实现了速度表、转速表、油量指示、温度指示等功能，并集成了动态数据采集、平滑动画等特性。采用四角布局设计，提供直观的车辆状态可视化反馈。

## 环境要求

- **操作系统**: Ubuntu 22.04
- **编译器**: gcc 11.3.0 或更高
- **CMake**: 3.22.1 或更高
- **MuJoCo**: 最新版本
- **其他依赖**: OpenGL, GLFW3

## 编译和运行

### 编译步骤

```bash
cd mujoco_mpc_m
mkdir -p build
cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j4
```

### 运行

```bash
cd bin
./mjpc --task SimpleCar
```

运行后，选择SimpleCar场景，可以看到屏幕四角的完整仪表盘HUD系统。

## 功能说明

### 已实现功能

#### 仪表显示功能

- [x] **速度表**（七段数码管风格）
  - 0-10 km/h 量程范围
  - 七段数码管数字显示
  - 根据速度变化的颜色指示（绿→黄→红）
  - 横向进度条显示
  - 半透明黑色背景 + 霓虹青色边框

- [x] **转速表**（七段数码管风格）
  - 0-500 RPM 量程范围
  - 七段数码管数字显示
  - 三段式颜色指示（青绿→橙→红）
  - 红线区域警告（400+ RPM）
  - 横向进度条显示
  - 半透明黑色背景 + 霓虹紫色边框

- [x] **燃油表**（数字显示 + 进度条）
  - 0-100% 动态显示
  - 横向进度条填充
  - 渐变色彩（绿→黄→红）
  - 霓虹黄色边框
  - 数字百分比显示
  - 基于速度和加速度的真实消耗模拟
  - 自动加油循环（<10%时重置）

- [x] **温度表**（数字显示 + 进度条）
  - 60-120°C 动态显示
  - 横向进度条填充
  - 渐变色彩（青→黄→红）
  - 霓虹绿色边框
  - 温度数值显示
  - 基于电机负载和转速的温度模拟

#### 技术特性

- [x] **指数平滑动画** - 消除数值抖动，流畅过渡
- [x] **四角布局设计** - 速度、转速、油量、温度分布在屏幕四角
- [x] **动态数据计算** - 实时采集MuJoCo仿真数据
- [x] **七段数码管渲染** - 经典数字显示风格
- [x] **霓虹配色方案** - 高对比度赛车HUD风格
- [x] **半透明面板** - 不遮挡主视图
- [x] **中文代码注释** - 提高可读性和可维护性

### 详细功能

#### 核心渲染功能
- [x] 七段数码管数字渲染
- [x] 半透明面板绘制
- [x] 横向进度条渲染
- [x] 动态颜色渐变
- [x] 霓虹边框效果

#### 数据处理功能
- [x] 速度数据提取（m/s → km/h）
- [x] RPM计算（基于轮速）
- [x] 燃油消耗模拟
- [x] 温度动态计算
- [x] 加速度计算
- [x] 位置追踪

---

## 文件说明

### 核心文件结构

```
mjpc/
├── dashboard_data.h           # 仪表盘数据结构及提取器（约133行）
├── dashboard_render.h         # 仪表盘渲染模块接口（约52行）
├── dashboard_render.cpp       # 仪表盘渲染核心实现（约489行）
└── tasks/simple_car/
    ├── simple_car.h          # SimpleCar任务头文件（含仪表盘接口）
    └── simple_car.cc         # SimpleCar任务逻辑及仪表盘集成
```

### 文件功能说明

#### 1. `dashboard_data.h` - 数据层

**功能**: 定义仪表盘数据结构和数据提取器

**核心内容**:
- `DashboardData` 结构体：存储所有仪表盘显示数据
- `DashboardDataExtractor` 类：从 MuJoCo 仿真中提取数据

**关键数据字段**:

```cpp
struct DashboardData {
  // 速度相关
  double speed;          // 速度 (m/s)
  double speed_kmh;      // 速度 (km/h)
  
  // 动力系统
  double rpm;            // 转速 (RPM)
  double fuel;           // 油量 (%)
  double temperature;    // 温度 (°C)
  
  // 位置信息
  double position_x, position_y, position_z;
  
  // 速度向量
  double velocity_x, velocity_y, velocity_z;
  
  // 加速度向量
  double acceleration_x, acceleration_y, acceleration_z;
};
```

**数据提取逻辑**:

```cpp
void update(const mjData* data, DashboardData& dashboard) {
  // 1. 从MuJoCo获取速度并计算合速度
  double vx = data->qvel[0];  // X方向速度
  double vy = data->qvel[1];  // Y方向速度
  dashboard.speed = sqrt(vx*vx + vy*vy);
  dashboard.speed_kmh = dashboard.speed * 3.6;  // 转换为 km/h

  // 2. 计算RPM（基于轮速）
  double wheel_radius = 0.03;  // 轮半径(m)
  double rotations_per_sec = dashboard.speed / (2.0 * PI * wheel_radius);
  dashboard.rpm = rotations_per_sec * 60.0;
  if (dashboard.rpm > 500) dashboard.rpm = 500;  // 上限值

  // 3. 模拟油量消耗
  double consumption_rate = 0.001;  // 基础消耗率
  double speed_factor = dashboard.speed / 2.0;  // 速度因子
  double accel_factor = fabs(data->qacc[0]) + fabs(data->qacc[1]);  // 加速度因子
  fuel_level -= consumption_rate * (1.0 + speed_factor + accel_factor*0.01);
  if (fuel_level < 10.0) fuel_level = 100.0;  // 自动加油

  // 4. 计算温度（基于RPM和电机负载）
  double motor_effort = fabs(data->ctrl[0]) + fabs(data->ctrl[1]);
  double temp_from_rpm = (dashboard.rpm / 500.0) * 40.0;  // RPM贡献(0-40°C)
  double temp_from_load = motor_effort * 30.0;  // 负载贡献(0-30°C)
  dashboard.temperature = 60.0 + temp_from_rpm + temp_from_load;
  if (dashboard.temperature > 120.0) dashboard.temperature = 120.0;  // 上限120°C
}
```

---

#### 2. `dashboard_render.h` - 接口层

**功能**: 定义渲染器类接口

**核心类**:

```cpp
class DashboardRenderer {
 public:
  // 构造函数
  DashboardRenderer(int window_width, int window_height);

  // 渲染HUD覆盖层
  void render(const DashboardData& data);

  // 更新窗口尺寸
  void resize(int width, int height);

 private:
  // 平滑动画变量
  float smoothed_speed_kmh_;
  float smoothed_rpm_;
  float smoothed_fuel_;
  float smoothed_temperature_;
  
  static constexpr float SMOOTHING = 0.15f;  // 平滑因子
  
  // HUD元素渲染函数
  void drawSpeedPanel(float x, float y);
  void drawRPMPanel(float x, float y);
  void drawFuelPanel(float x, float y);
  void drawTemperaturePanel(float x, float y);
  
  // 辅助绘制函数
  void drawPanel(...);
  void drawProgressBar(...);
  void drawSevenSegmentDigit(...);
  void drawSegment(...);
};
```

**关键参数**:
- `SMOOTHING = 0.15f`: 平滑动画因子（0-1范围）
  - 值越小，动画越慢越平稳
  - 值越大，动画越快越敏感

---

#### 3. `dashboard_render.cpp` - 实现层

**功能**: 仪表盘渲染核心实现（约489行）

**代码结构**:
```
1. 构造函数和初始化                      - 约20行
2. 渲染主函数 (render)                   - 约90行
3. 辅助绘制函数                          - 约140行
   - drawPanel: 半透明面板
   - drawProgressBar: 横向进度条
   - drawSegment: 七段数码管段
   - drawSevenSegmentDigit: 完整数字
   - drawLargeNumber: 多位数字
4. 速度表绘制 (drawSpeedPanel)          - 约70行
5. 转速表绘制 (drawRPMPanel)            - 约50行
6. 燃油表绘制 (drawFuelPanel)           - 约60行
7. 温度表绘制 (drawTemperaturePanel)    - 约50行
```

**主要功能实现**:

##### 四角布局设计

```cpp
void DashboardRenderer::render(const DashboardData& data) {
  // 应用平滑动画
  smoothed_speed_kmh_ = smoothed_speed_kmh_ * (1.0f - SMOOTHING) +
                        (float)data.speed_kmh * SMOOTHING;
  smoothed_rpm_ = smoothed_rpm_ * (1.0f - SMOOTHING) +
                  (float)data.rpm * SMOOTHING;
  // ...

  // 四角布局渲染
  // 左上角 - 速度面板 (240x120像素)
  drawSpeedPanel(30, height_ - 30 - 120);

  // 右上角 - 转速面板 (240x120像素)
  drawRPMPanel(width_ - 30 - 240, height_ - 30 - 120);

  // 左下角 - 油量面板 (240x100像素)
  drawFuelPanel(30, 30);

  // 右下角 - 温度表 (240x100像素)
  drawTemperaturePanel(width_ - 30 - 240, 30);
}
```

**布局示意**:
```
┌─────────────────────────────────────┐
│ 速度表                    转速表     │
│ 240x120px               240x120px  │
│ (左上角)                 (右上角)   │
│                                     │
│          主渲染视图                 │
│                                     │
│ 油量表                    温度表     │
│ 240x100px               240x100px  │
│ (左下角)                 (右下角)   │
└─────────────────────────────────────┘
```

##### 平滑动画算法

```cpp
// 指数平滑（Exponential Smoothing）
const float SMOOTHING = 0.15f;
smoothed_value = smoothed_value * (1.0f - SMOOTHING) +
                 actual_value * SMOOTHING;
```

##### 七段数码管渲染

```cpp
void DashboardRenderer::drawSevenSegmentDigit(float x, float y, char digit, 
                                               float scale, float r, float g, float b) {
  // 数字0-9对应的段状态（a,b,c,d,e,f,g）
  static const bool segments[10][7] = {
    {1,1,1,1,1,1,0}, // 0
    {0,1,1,0,0,0,0}, // 1
    {1,1,0,1,1,0,1}, // 2
    {1,1,1,1,0,0,1}, // 3
    {0,1,1,0,0,1,1}, // 4
    {1,0,1,1,0,1,1}, // 5
    {1,0,1,1,1,1,1}, // 6
    {1,1,1,0,0,0,0}, // 7
    {1,1,1,1,1,1,1}, // 8
    {1,1,1,1,0,1,1}  // 9
  };

  // 根据段状态绘制每个段...
}
```

##### 速度表实现（完整代码）

```cpp
void DashboardRenderer::drawSpeedPanel(float x, float y) {
  float panel_width = 240.0f;
  float panel_height = 120.0f;

  // 1. 绘制半透明面板和霓虹青色边框
  drawPanel(x, y, panel_width, panel_height, 0.0f, 1.0f, 1.0f);

  // 2. 标题文字 "SPEED"（用简单线条表示）
  glColor3f(0.0f, 1.0f, 1.0f);
  glLineWidth(2.0f);
  glBegin(GL_LINES);
  glVertex2f(x + 15, y + panel_height - 25);
  glVertex2f(x + 70, y + panel_height - 25);
  glEnd();
  glLineWidth(1.0f);

  // 3. 显示速度数值
  float speed_value = smoothed_speed_kmh_;
  if (speed_value > 10.0f) speed_value = 10.0f;

  // 4. 根据速度选择颜色
  float color_r, color_g, color_b;
  if (speed_value < 3.3f) {
    // 绿色 (0-3.3 km/h)
    color_r = 0.2f; color_g = 1.0f; color_b = 0.3f;
  } else if (speed_value < 6.7f) {
    // 黄色 (3.3-6.7 km/h)
    color_r = 1.0f; color_g = 1.0f; color_b = 0.0f;
  } else {
    // 红色 (6.7-10 km/h)
    color_r = 1.0f; color_g = 0.2f; color_b = 0.2f;
  }

  // 5. 绘制数字（使用七段数码管，格式: "X.X"）
  char speed_text[16];
  snprintf(speed_text, sizeof(speed_text), "%.1f", speed_value);

  float num_scale = 40.0f;
  float num_x = x + 20;
  float num_y = y + 40;

  // 使用七段数码管显示数字
  for (int i = 0; i < (int)strlen(speed_text); i++) {
    if (speed_text[i] == '.') {
      // 绘制小数点
      glColor3f(color_r, color_g, color_b);
      glBegin(GL_QUADS);
      glVertex2f(num_x, num_y);
      glVertex2f(num_x + 8, num_y);
      glVertex2f(num_x + 8, num_y + 8);
      glVertex2f(num_x, num_y + 8);
      glEnd();
      num_x += 15;
    } else {
      drawSevenSegmentDigit(num_x, num_y, speed_text[i], num_scale, 
                           color_r, color_g, color_b);
      num_x += num_scale * 0.6f;
    }
  }

  // 6. 单位 "km/h" 标识
  glColor3f(0.7f, 0.7f, 0.7f);
  glBegin(GL_LINES);
  glVertex2f(x + 170, y + 50);
  glVertex2f(x + 220, y + 50);
  glEnd();

  // 7. 绘制横向进度条
  float speed_progress = speed_value / 10.0f;
  drawProgressBar(x + 10, y + 10, panel_width - 20, 15,
                  speed_progress, color_r, color_g, color_b);
}
```

##### 燃油表实现（完整代码）

```cpp
void DashboardRenderer::drawFuelPanel(float x, float y) {
  float panel_width = 240.0f;
  float panel_height = 100.0f;

  // 1. 绘制面板背景和边框（黄色）
  drawPanel(x, y, panel_width, panel_height, 1.0f, 0.8f, 0.0f);
```
```cpp
  // 2. 标题文字 "FUEL"
  glColor3f(1.0f, 0.8f, 0.0f);
  glLineWidth(2.0f);
  glBegin(GL_LINES);
  glVertex2f(x + 15, y + panel_height - 20);
  glVertex2f(x + 60, y + panel_height - 20);
  glEnd();
  glLineWidth(1.0f);
```
```cpp
  // 3. 油量百分比
  float fuel_percent = smoothed_fuel_;
  if (fuel_percent < 0.0f) fuel_percent = 0.0f;
  if (fuel_percent > 100.0f) fuel_percent = 100.0f;
```
```cpp
  // 4. 根据油量选择颜色（渐变）
  float color_r, color_g, color_b;
  if (fuel_percent > 50.0f) {
    // 绿→黄渐变
    color_r = (100.0f - fuel_percent) * 2.0f / 100.0f;
    color_g = 1.0f;
    color_b = 0.2f;
  } else {
    // 黄→红渐变
    color_r = 1.0f;
    color_g = fuel_percent * 2.0f / 100.0f;
    color_b = 0.2f;
  }
```
```cpp
  // 5. 绘制数字显示
  char fuel_text[16];
  snprintf(fuel_text, sizeof(fuel_text), "%d", (int)(fuel_percent + 0.5));

  float num_scale = 30.0f;
  float num_x = x + 20;
  float num_y = y + 35;

  for (int i = 0; i < (int)strlen(fuel_text); i++) {
    drawSevenSegmentDigit(num_x, num_y, fuel_text[i], num_scale,
                         color_r, color_g, color_b);
    num_x += num_scale * 0.6f;
  }
```
```cpp
  // 6. 绘制 "%" 符号
  glColor3f(0.7f, 0.7f, 0.7f);
  glBegin(GL_LINES);
  glVertex2f(num_x + 5, num_y + 20);
  glVertex2f(num_x + 15, num_y + 30);
  glEnd();
```
```cpp
  // 7. 绘制横向进度条
  float fuel_progress = fuel_percent / 100.0f;
  drawProgressBar(x + 10, y + 10, panel_width - 20, 15,
                  fuel_progress, color_r, color_g, color_b);
}
```

---

#### 4. `simple_car.h` - 任务接口层

**功能**: SimpleCar 任务定义和仪表盘集成接口

**关键成员**:

```cpp
class SimpleCar : public Task {
 public:
  // 任务基本信息
  std::string Name() const override;
  std::string XmlPath() const override;
```
```cpp
  // 仪表盘相关方法
  void UpdateDashboardData(const mjModel* model, const mjData* data) const;
  const DashboardData& GetDashboardData() const { return dashboard_data_; }
```
```cpp  
  // 任务逻辑
  void TransitionLocked(mjModel* model, mjData* data) override;
  void ModifyScene(const mjModel* model, const mjData* data,
                   mjvScene* scene) const override;
```
```cpp
 protected:
  mutable DashboardData dashboard_data_;
  mutable std::unique_ptr<DashboardDataExtractor> data_extractor_;
};
```

---

#### 5. `simple_car.cc` - 任务实现层

**功能**: SimpleCar 任务逻辑和仪表盘数据更新

**仪表盘集成代码**:

```cpp
// 在ModifyScene中调用更新
void SimpleCar::ModifyScene(const mjModel* model, const mjData* data,
                             mjvScene* scene) const {
  // ... 其他场景修改代码 ...
  
  // 更新仪表盘数据
  UpdateDashboardData(model, data);
}

// 每帧更新仪表盘数据
void SimpleCar::UpdateDashboardData(const mjModel* model, 
                                     const mjData* data) const {
  // 1. 初始化数据提取器（首次调用时）
  if (!data_extractor_) {
    data_extractor_ = std::make_unique<DashboardDataExtractor>(model);
    printf("SimpleCar: 仪表盘数据提取器已初始化\n");
  }
```
```cpp
  // 2. 更新仪表盘数据
  data_extractor_->update(data, dashboard_data_);

  // 3. 定期输出诊断信息（每300帧约5秒）
  static int frame_count = 0;
  frame_count++;
  if (frame_count % 300 == 0) {
    printf("[SimpleCar::UpdateDashboardData] 速度=%.1f km/h, 转速=%.0f\n",
           dashboard_data_.speed_kmh, dashboard_data_.rpm);
    data_extractor_->print(dashboard_data_);
    fflush(stdout);
  }
}
```

---

## 实现亮点

### 1. 四角布局设计

#### 设计理念
- **视觉分散**: 信息分布在屏幕四角，避免视觉集中
- **空间利用**: 充分利用边角区域，主视图不受干扰
- **对称美观**: 左右对称布局，视觉平衡舒适
- **层次分明**: 主仪表（速度/转速）上方，辅助仪表（燃油/温度）下方

#### 布局优势
```
视觉效果:
┌─────────────────────────────────┐
│ [速度]              [转速]       │
│  左上                右上        │
│                                 │
│        主渲染视图                │
│                                 │
│ [燃油]              [温度]       │
│  左下                右下        │
└─────────────────────────────────┘
```

#### 响应式计算
```cpp
// 基于屏幕边距的绝对定位，自动适配不同窗口尺寸
// 左上角 - 速度面板
drawSpeedPanel(30, height_ - 30 - 120);

// 右上角 - 转速面板  
drawRPMPanel(width_ - 30 - 240, height_ - 30 - 120);

// 左下角 - 油量面板
drawFuelPanel(30, 30);

// 右下角 - 温度表
drawTemperaturePanel(width_ - 30 - 240, 30);

// 窗口放大 → 面板位置自动调整，保持边距
// 窗口缩小 → 面板位置自动调整，保持边距
```

---

### 2. 七段数码管风格设计

#### 设计优势
- **经典赛车风格**: 模拟传统赛车数字显示
- **高可读性**: 清晰的数字显示，快速识别
- **动态颜色**: 根据数值变化显示不同颜色
- **节省空间**: 紧凑的数字显示，不占用过多空间
### 3. 平滑动画系统

#### 指数平滑算法
```cpp
// 平滑因子：0.15（经验最优值）
const float SMOOTHING = 0.15f;

// 每帧更新（60 FPS）
smoothed_speed = smoothed_speed * (1.0f - SMOOTHING) + 
                 actual_speed * SMOOTHING;
smoothed_rpm = smoothed_rpm * (1.0f - SMOOTHING) + 
               actual_rpm * SMOOTHING;
smoothed_fuel = smoothed_fuel * (1.0f - SMOOTHING) + 
                actual_fuel * SMOOTHING;
smoothed_temperature = smoothed_temperature * (1.0f - SMOOTHING) + 
                       actual_temperature * SMOOTHING;
```

**效果对比**:
- **无平滑**: 数值剧烈抖动±5单位，视觉混乱
- **有平滑**: 数值平稳过渡，响应灵敏，视觉舒适

**参数选择**:
- α = 0.05: 太平滑，响应慢，延迟明显
- α = 0.15: **最佳平衡**，流畅且灵敏
- α = 0.30: 响应快，但仍有轻微抖动
- α = 0.50: 响应很快，抖动明显

**数学原理**:
```
新平滑值 = 旧平滑值 × (1-α) + 新实际值 × α

其中 α 为平滑因子，控制响应速度
α 越大 → 响应越快，但越不平滑
α 越小 → 越平滑，但响应越慢
```

---

### 4. 辅助绘制函数实现

#### 半透明面板绘制
```cpp
void DashboardRenderer::drawPanel(float x, float y, float width, float height,
                                  float border_r, float border_g, float border_b) {
  // 1. 半透明黑色背景（75%透明度）
  glColor4f(0.0f, 0.0f, 0.0f, 0.75f);
  glBegin(GL_QUADS);
  glVertex2f(x, y);
  glVertex2f(x + width, y);
  glVertex2f(x + width, y + height);
  glVertex2f(x, y + height);
  glEnd();
```
```cpp
  // 2. 霓虹色边框（3像素宽）
  glColor3f(border_r, border_g, border_b);
  glLineWidth(3.0f);
  glBegin(GL_LINE_LOOP);
  glVertex2f(x, y);
  glVertex2f(x + width, y);
  glVertex2f(x + width, y + height);
  glVertex2f(x, y + height);
  glEnd();
  glLineWidth(1.0f);
}
```

#### 横向进度条绘制
```cpp
void DashboardRenderer::drawProgressBar(float x, float y, float width, float height,
                                        float progress, float r, float g, float b) {
  // 限制进度范围 [0, 1]
  if (progress < 0.0f) progress = 0.0f;
  if (progress > 1.0f) progress = 1.0f;
```
```cpp
  // 1. 背景条（深灰）
  glColor4f(0.15f, 0.15f, 0.15f, 0.9f);
  glBegin(GL_QUADS);
  glVertex2f(x, y);
  glVertex2f(x + width, y);
  glVertex2f(x + width, y + height);
  glVertex2f(x, y + height);
  glEnd();
```
```cpp
  // 2. 填充进度（彩色）
  float fill_width = width * progress;
  glColor3f(r, g, b);
  glBegin(GL_QUADS);
  glVertex2f(x, y);
  glVertex2f(x + fill_width, y);
  glVertex2f(x + fill_width, y + height);
  glVertex2f(x, y + height);
  glEnd();
```
```cpp
  // 3. 边框（灰色）
  glColor3f(0.5f, 0.5f, 0.5f);
  glLineWidth(1.5f);
  glBegin(GL_LINE_LOOP);
  glVertex2f(x, y);
  glVertex2f(x + width, y);
  glVertex2f(x + width, y + height);
  glVertex2f(x, y + height);
  glEnd();
  glLineWidth(1.0f);
}
```

---

## 技术难点及解决方案

### 难点1：OpenGL状态管理

**问题**: 2D仪表盘绘制会影响3D场景渲染吗？

**挑战**:
- 仪表盘使用2D正交投影
- 3D场景使用透视投影
- 仪表盘禁用了深度测试和光照
- 需要确保互不干扰

**解决方案**:
```cpp
void DashboardRenderer::render(const DashboardData& data) {
  // 1. 保存当前OpenGL状态
  GLint old_matrix_mode;
  glGetIntegerv(GL_MATRIX_MODE, &old_matrix_mode);
  glPushAttrib(GL_ALL_ATTRIB_BITS);
```
```cpp
  // 2. 设置2D渲染状态
  glMatrixMode(GL_PROJECTION);
  glPushMatrix();
  glLoadIdentity();
  glOrtho(0, width_, 0, height_, -1, 1);  // 2D正交投影
```
```cpp
  glMatrixMode(GL_MODELVIEW);
  glPushMatrix();
  glLoadIdentity();
```
```cpp
  glDisable(GL_DEPTH_TEST);  // 禁用深度测试
  glDisable(GL_LIGHTING);    // 禁用光照
  glDisable(GL_TEXTURE_2D);  // 禁用纹理
  glEnable(GL_BLEND);        // 启用透明度
  glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
```
```cpp
  // 3. 绘制仪表盘
  drawSpeedPanel(30, height_ - 30 - 120);
  drawRPMPanel(width_ - 30 - 240, height_ - 30 - 120);
  drawFuelPanel(30, 30);
  drawTemperaturePanel(width_ - 30 - 240, 30);

  glFlush();
```
```cpp
  // 4. 恢复OpenGL状态
  glDisable(GL_BLEND);
  glEnable(GL_DEPTH_TEST);
  glEnable(GL_LIGHTING);

  glPopMatrix();
  glMatrixMode(GL_PROJECTION);
  glPopMatrix();
  glPopAttrib();
  glMatrixMode(old_matrix_mode);
}
```

**效果**: 仪表盘和3D场景互不干扰，状态切换无缝

---

### 难点2：数字显示位置的动态居中

**问题**: 不同位数的数字（如9, 99, 100）宽度不同，如何居中对齐？

**挑战**:
- 1位数: 宽度约9px
- 2位数: 宽度约18px  
- 3位数: 宽度约27px
- 需要根据数值动态调整X偏移量

**解决方案**:
```cpp
// 智能居中算法
int value_int = static_cast<int>(value + 0.5);
float digit_offset_x;

if (value_int >= 100) {
  digit_offset_x = -13.0f;  // 3位数: 居中偏移-13px
} else if (value_int >= 10) {
  digit_offset_x = -9.0f;   // 2位数: 居中偏移-9px
} else {
  digit_offset_x = -4.5f;   // 1位数: 居中偏移-4.5px
}

// 最终位置 = 面板中心 + 动态偏移
float final_x = panel_center_x + digit_offset_x;
drawNumber(final_x, y, scale, value_int, r, g, b);
```

**效果**: 所有数字完美居中，视觉整齐

---

### 难点3：小数点的正确显示

**问题**: 速度显示为"X.X"格式，如何处理小数点？

**挑战**:
- 小数点不是标准七段数码管字符
- 需要单独绘制小数点
- 小数点的宽度和间距需要特殊处理

**解决方案**:
```cpp
// 在绘制数字时检测小数点
for (int i = 0; i < (int)strlen(speed_text); i++) {
  if (speed_text[i] == '.') {
    // 绘制小数点（小方块）
    glColor3f(color_r, color_g, color_b);
    glBegin(GL_QUADS);
    glVertex2f(num_x, num_y);
    glVertex2f(num_x + 8, num_y);
    glVertex2f(num_x + 8, num_y + 8);
    glVertex2f(num_x, num_y + 8);
    glEnd();
    num_x += 15;  // 小数点后移动较小距离
  } else {
    // 绘制普通数字
    drawSevenSegmentDigit(num_x, num_y, speed_text[i], 
                         num_scale, color_r, color_g, color_b);
    num_x += num_scale * 0.6f;  // 数字后移动标准距离
  }
}
```

**效果**: 小数点位置准确，与数字协调

---

### 难点4：颜色渐变的平滑过渡

**问题**: 如何实现油量表的绿→黄→红平滑渐变？

**挑战**:
- 需要在50%处实现颜色转折
- 避免颜色突变，保持平滑
- 三个颜色通道需要独立计算

**解决方案**:
```cpp
// 分段线性插值
float color_r, color_g, color_b;

if (fuel_percent > 50.0f) {
  // 上半段: 绿色(0,1,0.2) → 黄色(1,1,0.2)
  // R通道: 0 → 1（线性增长）
  color_r = (100.0f - fuel_percent) * 2.0f / 100.0f;
  color_g = 1.0f;
  color_b = 0.2f;
} else {
  // 下半段: 黄色(1,1,0.2) → 红色(1,0,0.2)
  // G通道: 1 → 0（线性降低）
  color_r = 1.0f;
  color_g = fuel_percent * 2.0f / 100.0f;
  color_b = 0.2f;
}
```

**效果**: 颜色渐变平滑自然，无突变
---
## 参考文献

- [MuJoCo 官方文档](https://mujoco.org/)
- [SimpleCar 模型文件](mjpc/tasks/simple_car/)
- [OpenGL 2.0 文档](https://www.opengl.org/documentation/)
- [编译配置](mujoco_mpc_m/CMakeLists.txt)

---