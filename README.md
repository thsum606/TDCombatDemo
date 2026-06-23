# 🏰 TDCombatDemo — 塔防小游戏

基于 **Qt6 + C++17** 的塔防游戏，包含 3 关递增难度、4 种敌人、3 种炮塔、状态效果系统、音频系统和完整 UI。

---

## 🔧 环境要求

| 组件 | 说明 |
|------|------|
| 操作系统 | Windows 10/11 64位 |
| 编译器 | MSYS2 UCRT64 (GCC 15.2+) |
| 框架 | Qt 6.10 (含 QtMultimedia) |
| 构建工具 | qmake6 + mingw32-make |
| 音频后端 | Qt6 Multimedia + FFmpeg backend |

### 安装 Qt6 依赖（MSYS2 UCRT64）

```bash
pacman -S mingw-w64-ucrt-x86_64-qt6-base \
          mingw-w64-ucrt-x86_64-qt6-multimedia \
          mingw-w64-ucrt-x86_64-qt6-multimedia-ffmpeg
```

---

##  快速开始

### 编译

```powershell
# 方式一：使用脚本
.\build.ps1

# 方式二：手动编译
$env:PATH = "D:\msys64\ucrt64\bin;C:\Windows\System32;C:\Windows"
cd <项目根目录>
qmake6 TDCombatDemo.pro
mingw32-make -j4
```

编译产物 `TDCombatDemo.exe` 在 `bin/` 目录。

### 运行

```powershell
# 方式一：使用脚本
.\run.ps1

# 方式二：手动运行
$env:PATH = "D:\msys64\ucrt64\bin;C:\Windows\System32;C:\Windows"
cd bin
.\TDCombatDemo.exe
```

> ⚠️ PATH 中必须包含 MSYS2 UCRT64 的 `bin` 目录，且不要混入其他 Qt 版本（如 conda 的 Qt）。

---

## 📁 项目结构

```
TDCombatDemo/
├── README.md                  ← 本文件
├── TDCombatDemo.pro           ← Qt6 qmake 项目文件
├── build.ps1                  ← 一键编译脚本
├── run.ps1                    ← 一键运行脚本
├── bin/
│   └── TDCombatDemo.exe       ← 编译产物
└── src/
    ├── main.cpp               ← 程序入口
    ├── audio/                 ← 音频系统 & 资源
    │   ├── AudioManager.*        背景音乐/音效管理器
    │   ├── res/bgm.mp3           背景音乐（循环播放）
    │   └── sfx_*.wav             各类音效文件
    ├── core/
    │   └── combat_defines.h      Vec2、EntityHandle、枚举、伤害/状态结构体
    ├── combat/
    │   └── combat_system.*       战斗系统（塔管理、更新循环、金币系统）
    ├── enemy/
    │   ├── i_enemy.h             敌人接口（IEnemy/IEnemyView/ICombatSink）
    │   └── enemy_sample.*        敌人实现 + EnemyWorldSample 管理器
    ├── status/
    │   └── status_effect.*       减速/中毒/眩晕/易伤 4 种状态处理器
    ├── tower/
    │   └── tower.*               TowerModel、塔基类、箭塔/炮塔/减速塔
    ├── bullet/
    │   └── bullet.*              追踪弹/拦截弹/溅射弹/减速弹
    ├── targeting/
    │   ├── i_target_selector.*   最远/最近/最弱/最强 4 种锁定策略
    │   └── i_target_provider.*   TargetingPipeline 流水线
    ├── spatial/
    │   └── spatial_grid.*        UniformGridSpatialIndex 空间索引（溅射查询）
    └── ui/
        ├── main_window.*         主窗口 + 游戏循环 + 渲染
        ├── tower_shop.*          塔购买商店栏
        ├── tower_info_panel.*    塔信息面板（升级/出售）
        └── SettingsDialog.*      设置弹窗（音量/关卡选择/重新开始）
```

---

## 🎮 游戏特性

### 3 关递增难度

| 关卡 | 名称 | 路线 | 波次 | 新敌人 | 起始金币 |
|------|------|------|------|--------|----------|
| 1 | 直线小道 | 水平直线 | 5 | Fast, Normal | 300 |
| 2 | 曲折走廊 | L 形拐弯 | 7 | + Tank | 400 |
| 3 | 蛇形险路 | S 形 7 段弯道 | 10 | + Elite (第3波起) | 500 |

### 4 种敌人

| 类型 | 颜色 | 速度 | 生命 | 碰撞半径 | 出现关卡 |
|------|------|------|------|----------|----------|
| 🟡 Fast 快速兵 | 黄色 | 120 | 50 | 8 | 全部 |
| ⚪ Normal 普通兵 | 灰色 | 70 | 100 | 10 | 全部 |
| 🟠 Tank 坦克兵 | 橙色 | 40 | 250 | 14 | 第2关起 |
| 🟣 Elite 精英兵 | 紫色 | 55 | 500 | 16 | 第3关起 |

### 3 种炮塔

| 塔 | 造价 | 伤害 | 射程 | 射速 | 特效 |
|----|------|------|------|------|------|
| 🏹 箭塔 Arrow | 50G | 物理 | 标准 | 快 | 单体高射速 |
| 💣 炮塔 Cannon | 80G | 爆炸 | 略短 | 慢 | 溅射范围伤害 |
| ❄️ 减速塔 Slow | 60G | 魔法 | 略长 | 中 | 附加减速 Debuff |

- 每种塔最多升级到 **3 级**，升级提升伤害 50%、射程 10%、缩短冷却
- 出售炮塔返还 **50%** 金币

### 4 类子弹

| 子弹 | 来源 | 外观 | 伤害类型 | 特性 |
|------|------|------|----------|------|
| 拦截弹 Intercept | 箭塔 | 青色箭头 | 物理 | 直击单体 |
| 溅射弹 Splash | 炮塔 | 橙红火球 | 爆炸 | 命中后溅射范围伤害 |
| 减速弹 Slow | 减速塔 | 蓝白冰晶 | 魔法 | 附加减速状态 |
| 追踪弹 Homing | (通用) | 取决于伤害类型 | — | 追踪目标 |

### 状态效果系统

| 效果 | 机制 | 叠加策略 |
|------|------|----------|
| 🧊 减速 Slow | 降低移动速度 | 最强效果覆盖，刷新时间 |
| ☠️ 中毒 Poison | 持续扣血(DOT) | 可叠加层数（上限5），每层独立刷新 |
| 💫 眩晕 Stun | 暂停移动 | 刷新持续时间 |
| 💔 易伤 Vulnerability | 受到的伤害增加 | 可叠加（上限60%）|

### 目标选择策略

炮塔通过 `TargetingPipeline` 流水线锁定敌人，支持 4 种策略：
- **最远路径进度** — 优先攻击快要到达终点的敌人
- **最近敌人** — 优先攻击距离塔最近的
- **最弱敌人** — 优先收残血
- **最强敌人** — 优先集火高血量

---

## 🎹 操作说明

| 操作 | 方式 |
|------|------|
| 🏗️ 选择炮塔 | 点击右侧商店按钮（箭塔/炮塔/减速塔） |
| 📍 放置炮塔 | 选择后点击地图上绿色可建造区域 |
| 🖱️ 选中炮塔 | 点击地图上已有的炮塔查看信息 |
| ⬆️ 升级炮塔 | 选中后点击右侧「升级」按钮 |
| 💰 出售炮塔 | 选中后点击右侧「出售」按钮 |
| ⏯️ 暂停/继续 | 点击「暂停」按钮（暂停时仍可建造） |
| ⏩ 加速 | 点击「加速」按钮切换 1x / 2x 速度 |
| 🎚️ 音量设置 | 点击「游戏设置」调整音乐/音效音量 |
| 🔄 切换关卡 | 在设置弹窗中选择关卡 |
| 🔁 重新开始 | 在设置弹窗中点击「重新开始」 |

---

##  音频素材

音效与背景音乐来自以下免费素材库：

- 背景音乐：XtremFreddy — Game Music Loop 7
- 射击/爆炸/力场音效：**Kenney Sci-Fi Sounds** (CC0 1.0)
- 击中音效：**Kenney Impact Sounds** (CC0 1.0)
- UI 升级音效：**Kenney Interface Sounds** (CC0 1.0)

所有 Kenney 素材均采用 [CC0 1.0 Universal](https://creativecommons.org/publicdomain/zero/1.0/) 协议，可自由使用。

---

## ⚙️ 技术要点

- **游戏循环**：QTimer 驱动 ~60 FPS，支持 2x 加速
- **敌人移动**：基于路径点插值，沿预设路线行进
- **碰撞检测**：子弹-敌人距离判定 + UniformGridSpatialIndex 空间索引加速溅射查询
- **音频**：`QMediaPlayer` + `QAudioOutput`，BGM 通过 `playbackStateChanged` 信号实现无缝循环
- **UI 渲染**：`QGraphicsScene` / `QGraphicsView` 实时绘制所有游戏对象

---

## 📄 许可

本项目为课程作业，仅供学习交流使用。音频素材遵循各自原许可协议。


### 第一步：安装 MSYS2

1. 下载 MSYS2：https://www.msys2.org/
2. 安装到 `D:\msys64`（推荐，不装C盘）
3. 安装完成后会自动打开 MSYS2 终端，运行：
   ```bash
   pacman -Syu
   ```
4. 重启 MSYS2 终端后，安装 UCRT64 工具链和 Qt6：
   ```bash
   pacman -S mingw-w64-ucrt-x86_64-gcc
   pacman -S mingw-w64-ucrt-x86_64-qt6-base
   pacman -S mingw-w64-ucrt-x86_64-ninja
   pacman -S mingw-w64-ucrt-x86_64-cmake
   ```

### 第二步：验证安装

打开 PowerShell，运行：
```powershell
$env:PATH = "D:\msys64\ucrt64\bin;C:\Windows\System32;C:\Windows"
g++ --version
qmake6 --version
```
应该显示 GCC 和 Qt6 版本信息。

### 第三步：编译游戏

```powershell
cd d:\homework
.\build.ps1
```

编译成功后在 `bin\` 目录下生成 `TDCombatDemo.exe`。

### 第四步：运行游戏

```powershell
.\run.ps1
```

或者直接双击 `bin\TDCombatDemo.exe`（需要先设置 PATH 环境变量）。

---

## 🏗️ 架构设计

### 核心架构

```
┌─────────────────────────────────────────────────────────┐
│                    MainWindow (UI)                       │
│  ┌──────────┐  ┌──────────┐  ┌────────────────────┐    │
│  │TowerShop │  │TowerInfo │  │  QGraphicsScene     │    │
│  │          │  │Panel     │  │  (游戏画面)          │    │
│  └──────────┘  └──────────┘  └────────────────────┘    │
│                                                         │
│  gameLoop() —— 每 16ms 执行：                            │
│    1. 波次逻辑 (m_betweenWaves → startNextWave)         │
│    2. 敌人生成 (spawnEnemy + setWaypoints)              │
│    3. 被动金币 (3G/s，暂停时停止)                        │
│    4. EnemyWorld.tick() — 敌人移动 + 状态效果            │
│    5. 击杀金币奖励 (10G/只)                              │
│    6. 空间索引重建 (spatialIndex)                        │
│    7. CombatSystem.update() — 塔开火                    │
│    8. updateBullets() — 子弹飞行 + 命中检测              │
│    9. 漏怪检测 + 波次完成检查                            │
│   10. drawGameObjects() — 渲染                          │
└─────────────────────────────────────────────────────────┘
```

### 数据流

```
Tower ──fireAt()──▶ Bullet ──update()──▶ ICombatSink.applyHit()
                      │                        │
                      │ segCircleIntersect     ▼
                      │                   Enemy.applyHit()
                      ▼                        │
                 IEnemyView               StatusEffectManager
                 (查询目标)                    │
                                         IStatusHandler
                                         (减速/中毒/眩晕/易伤)
```

### 敌人路径点移动

敌人不再简单向右移动，而是沿关卡定义的路径点（waypoints）逐段行进：

```
waypoints = [{0,325}, {275,125}, {275,475}, {700,475}]
             起点 → 拐弯点1 → 拐弯点2 → 终点
```

每帧 `tickMovement()` 向下一路径点移动，到达后切换。同时更新 `m_velocity` 反映实际运动方向，确保拦截弹能正确预测。

### 50×50 格子系统

- 地图 700×600 → 14列×12行
- 每格 50×50 像素
- 路径精确占整格（`isCellOnPath` 用路径半宽精确判定）
- 建塔时自动吸附到格子中心
- 鼠标悬停显示绿/红预览

---

## 📄 文件清单

| 文件 | 说明 |
|------|----------|------|
| `combat_defines.h` |  Vec2、EntityHandle、枚举、HitPayload 等数据结构 |
| `combat_system.h/cpp` | 战斗系统：塔管理、update 循环 |
| `i_enemy.h` | IEnemy、IEnemyView、ICombatSink 接口 |
| `enemy_sample.h/cpp` |  敌人实现 + 路径点移动 + 世界管理器 |
| `status_effect.h/cpp` |  4 种状态处理器 + StatusEffectManager |
| `tower.h/cpp` | TowerModel、Tower 基类、3 种塔子类 |
| `bullet.h/cpp` |  Bullet 基类、4 种子弹 + 拦截/碰撞检测 |
| `i_target_selector.h/cpp` |  4 种目标选择策略 |
| `i_target_provider.h/cpp` |  TargetingPipeline |
| `spatial_grid.h/cpp` |  UniformGridSpatialIndex |
| `main_window.h/cpp` |  主窗口、游戏循环、渲染、波次系统 |
| `tower_shop.h/cpp` | 塔商店 UI |
| `tower_info_panel.h/cpp` |  塔信息面板 |
| `main.cpp` |  程序入口 |

---


