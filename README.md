# I_HAVE_A_DREAM-demo-version-1.0

I have a dream 群里的东西。

## 代码结构

程序入口只负责组合并启动游戏：

```text
main
  → GameEngine（窗口、主循环、场景生命周期）
      → Scene 接口
          → GameScene（当前关卡的内容与执行顺序）
              → entities / systems / input / rendering
```

`src/` 按职责划分：

- `engine/`：游戏运行框架和通用场景接口。
- `scenes/`：具体场景；当前游戏内容位于 `GameScene`。
- `entities/`：玩家、敌人、影子和物品等实体状态。
- `systems/`：玩家动作、战斗、平台、弹道和影子生命周期规则。
- `input/`：把键盘、手柄等设备输入转换成统一操作状态，不直接控制实体。
- `rendering/`：角色素材、角色表现、HUD 绘制和 UI 文字（`UiText`）。
- `localization/`：读取 `lang/` 里的语言文件，把语言 key 换成文字。

玩家控制遵循单向依赖：

```text
键盘 / 后续手柄
  → PlayerController
      → PlayerInputState（设备无关的本帧操作意图）
          → PlayerActionSystem
              → Player / PlayerShadow 的移动、跳跃、攻击、防御与闪避方法
```

`Player` 与 `PlayerShadow` 不引用输入控制器、按键或输入状态，也没有 `applyInput()`。左右输入冲突、无方向闪避和影子技能同步等“如何解释操作”的规则集中在 `PlayerActionSystem`；角色实体只保存自身状态并执行明确的领域动作。因此后续接入手柄、AI 或操作回放时，只需生成 `PlayerInputState`，无需修改角色。

`GameScene` 的帧更新只负责按固定顺序编排功能阶段：玩家动作、主要角色物理、短时表现、友方弹道生成、敌军战斗、弹道结算、玩家生命周期、友方近战、击杀经验、影子生命周期。每个阶段由一个具名 `update...()` 或 `spawn...()` 函数负责，具体规则留在对应 System 或阶段 helper 中。`updateWithInput()` 允许手柄、AI、回放和测试直接提交设备无关输入，同时复用完全相同的帧管线。

## 编码约定

项目自有的 C++ 代码（`src/` 与 `tests/`）不使用 lambda。可复用的局部逻辑应提取为具名成员 helper 或静态 helper；需要携带上下文的回调使用具名 callable helper，并明确其引用对象的生命周期。第三方依赖保持上游实现，不纳入该约定。

## 游戏流程状态

完整设计见 `src/engine/state.md`。目前已实现引擎层的三类状态，每类只由一个模块拥有和修改，其他模块只读或订阅：

| 状态 | 取值 | 拥有者 |
| --- | --- | --- |
| `AppState`（`engine/app_state.h`） | `Booting`、`MainMenu`、`Loading`、`InGame`、`Exiting` | `GameEngine` |
| 暂停（`engine/pause_controller.h`） | 按 `PauseReason` 记录暂停来源 | `GameEngine` 内的 `PauseController` |
| `LevelState`（`scenes/level_state.h`） | `Preparing`、`InProgress`、`Victory`、`Defeat` | `GameScene` |

当前版本启动时 AppState 先进入 `MainMenu`（主页面），点 `TRAINING` 后经历 `MainMenu → Loading → InGame`，退出时进入终态 `Exiting`。`GameScene` 加载完成后 LevelState 从 `Preparing` 进入 `InProgress`；只有 `InProgress` 时才推进世界。胜负条件尚未实现，收到 `GameEvent::LevelCompleted / LevelFailed` 时会切到 `Victory / Defeat`。

暂停不是 AppState：暂停期间仍是 `InGame`，只是引擎不再调用场景的 `update()`，角色、敌人、弹道、技能冷却和影子生命周期全部停止。游玩中按 `Esc` 或窗口失去焦点都会打开暂停菜单，选择继续后才恢复。

两种状态都基于通用模板 `StateMachine<T>`（`engine/state_machine.h`）：每种状态都有一张允许的转换表，不允许的切换返回 `false` 且不发事件。状态真正改变时发送 `StateChangedEvent<T>`，音乐、UI 等系统可以通过 `GameEngine::getAppStateMachine()` 或 `GameScene::getLevelStateMachine()` 取得只读引用，用 `addStateChangedListener()` 监听，不再需要时用返回的 ID 调用 `removeStateChangedListener()`。

## 实体状态

每个角色（`Character`）自己拥有三类状态，设计细节见 `src/engine/state.md`：

| 状态 | 取值 | 说明 |
| --- | --- | --- |
| `MovementState`（`entities/movement_state.h`） | `Grounded`、`Rising`、`Falling` | 由物理每帧推导；`isGrounded()` 由它得出 |
| `LifeState`（`entities/life_state.h`） | `Alive`、`Dying`、`Dead` | 血量归零先进入死亡演出（主角 1 秒、敌人 0.5 秒）；`isAlive()` 只在 `Alive` 时为 true |
| `ActionState`（`entities/action_state.h`） | `None`、`Attacking`、`Blocking`、`Dodging`、`Hurt` | 互斥，所有动作计时在角色自己身上；`isDefending()`、`isDodging()` 由它得出 |

闪避和受击硬直期间 `isInvulnerable()` 为 true，攻击和子弹都会穿过。`LifeState`、`ActionState` 同样基于 `StateMachine<T>`，可以通过 `getLifeStateMachine()`、`getActionStateMachine()` 订阅变化。

主角死亡演出结束后关卡进入 `Defeat`，弹出死亡页面（`engine/defeat_menu.h`）：`CONTINUE` 暂时回到出生点重开本关，`SAVE & QUIT` 与暂停菜单相同。死亡页面不能用 `Esc` 关闭。

测试场景左右各有一个敌人（`entities/enemies/`）：左边的 `MeleeEnemy` 每 0.1 秒挥一次刀（用于测试受击硬直），右边的 `RangedEnemy` 每 2 秒射一发子弹（飞 250 像素），都不会移动。主角远程攻击距离为 720 像素。子弹飞多远由发射者的远程攻击距离决定。

## 主页面

启动游戏后先显示主页面（`engine/main_menu.h`），标题 `I Have A Dream`，四个按钮：

- `SELECT LEVEL`（选择关卡）：可以点击，目前只显示 `LEVEL SELECT - COMING SOON` 提示，没有后续内容。
- `TRAINING`（训练）：加载并进入当前的测试场景。
- `SETTINGS`（设置）：打开和暂停菜单共用的设置页：`FULLSCREEN` 切换全屏，`LANGUAGE` 切换语言，`BACK` 返回；`Esc` 也能返回。
- `QUIT GAME`（退出游戏）：直接退出。

可用 `W/S` 或方向键选择、`Enter`/`Space` 确认，也可以用鼠标悬停和点击。主页面按 `Esc` 不会退出或暂停。
按钮和背景都是占位符：把图片放到 `assets/main_menu_background.png`（工作目录或可执行文件旁）就会替换占位背景，按钮目前是纯色圆角矩形。

## 暂停菜单与存档

游玩中按 `Esc` 打开暂停菜单。菜单提供五个选项：

- `RESUME`：继续游戏；在暂停菜单再次按 `Esc` 也可以继续。
- `SETTINGS`：进入设置页（与主页面共用）；可切换全屏和语言，返回后回到暂停菜单。
- `SAVE`：保存后继续停留在暂停菜单。
- `MAIN MENU`：先弹出确认页，选 `YES` 后返回主页面（目前不存档，场景保持原样，再次进入训练会接着上次的进度）。
- `SAVE & QUIT`：先弹出确认页，选 `YES` 后保存，成功才退出；如果保存失败，会回到菜单并显示错误，不会丢弃进度后强制退出。

确认页（`engine/confirm_menu.h`）打开时默认选中 `NO`，可用 `A/D`、左右方向键或鼠标选择，`Esc` 等于 `NO`。死亡页面的 `SAVE & QUIT` 也会先确认。

所有页面（主页面、暂停菜单、设置、死亡页面、确认页）由 `GameEngine` 的页面栈 `UIPageStack`（`engine/ui_page_stack.h`）管理，详见 `engine/state.md` 的 UIPage 一节。

菜单支持 `W/S`、上下方向键、Enter、空格和鼠标。

当前存档格式版本为 `1`，保存场景 ID 及玩家位置、生命、等级、经验、金币和朝向。敌人复活计时、影子、弹道和技能短冷却属于瞬时战斗状态，不写入存档；读取存档入口将在后续主菜单中接入。

默认存档位置：

- macOS：`~/Library/Application Support/I_HAVE_A_DREAM/savegame.sav`
- Windows：`%APPDATA%\I_HAVE_A_DREAM\savegame.sav`
- Linux：`$XDG_DATA_HOME/I_HAVE_A_DREAM/savegame.sav`；未设置时使用 `~/.local/share/I_HAVE_A_DREAM/savegame.sav`

## 语言与字体

界面上的文字都不写在代码里，代码只写语言 key，文字放在 `lang/` 文件夹：

- `lang/en.json`（英文）、`lang/zh.json`（中文）。按页面分组，例如 `"pause": {"resume": "继续游戏"}` 对应 key `pause.resume`。
- 代码里用 `UiText` 取文字和绘制：`text.drawCentered(text.text("pause.title"), y, 32, RAYWHITE)`。不要直接用 `DrawText` 画界面文字。
- 找不到的 key 先用英文，英文也没有就直接显示 key，漏翻译一眼就能看出来。
- 新增文字：在每个语言文件里加同一个 key。测试会检查所有语言文件的 key 和 `en.json` 一致。
- 新增语言：在 `lang/` 里放一个新的 `<code>.json`，写好 `"language": {"name": "..."}`，设置页的语言选项会自动包含它。
- 修改了 `lang/` 里的文件后重新构建一次，才会复制到 `build-arm64/lang/`；字体只包含启动时语言文件里出现过的字，加了新字要重启游戏。

玩家选的语言和是否全屏保存在 `settings.json`，和存档在同一个目录（macOS 为 `~/Library/Application Support/I_HAVE_A_DREAM/settings.json`），重启游戏后保持。第一次启动使用 `engine/game_config.h` 里的 `DEFAULT_LANGUAGE`（目前是 `zh`），窗口模式。删除这个文件即可恢复默认设置。

字体是 Fusion Pixel 12px 简体中文版（`assets/fonts/fusion-pixel-12px-proportional-zh_hans.ttf`，SIL OFL 1.1 许可，许可证在 `assets/fonts/OFL.txt`）。像素字体只有在 12 的整数倍时才清晰，所以 `UiText` 会把字号对齐到 12、24、36、48……

# 背景：
背景是中式朋克和赛博朋克的世界观下，人们考道兵作战。道兵是一群有科技支持的统一同质化的军队，使用符咒，铜钱和唐刀为武器，可以使用出一些类似于修仙里的能力，比如符文定神，开立场，回血，铜钱远程攻击，埋伏陷阱，唐刀劈砍格挡。

## 构建、运行与测试

### 准备工具

- CMake 3.20 以上、Ninja、C++17 编译器。
- macOS：安装 Xcode 命令行工具（`xcode-select --install`），再用 Homebrew 安装 `cmake` 和 `ninja`。
- Linux：另外需要 `libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev libgl1-mesa-dev`。
- raylib 和 GoogleTest 优先使用 `third_party/` 下的本地副本，没有时会自动下载。第一次配置需要联网，可能要 5–10 分钟。

### macOS（Apple Silicon）

M1/M2/M3 等芯片的 Mac 必须使用 arm64 原生的 cmake 和 ninja。如果它们装在 `/usr/local/bin`（旧的 Intel 版 Homebrew），整个构建会在 Rosetta 下以 x86_64 运行，编译时报 `xcrun: error: unable to load libxcrun ... need 'x86_64'`。

检查与修复：

```bash
file "$(which cmake)" "$(which ninja)"   # 应显示 arm64，而不是只有 x86_64
uname -m                                  # 终端本身也应显示 arm64

# 如果显示 x86_64：
/opt/homebrew/bin/brew install cmake ninja   # 没有 /opt/homebrew 时先按 brew.sh 安装 Homebrew
export PATH="/opt/homebrew/bin:$PATH"        # 可写进 ~/.zshrc
rm -rf build                                 # 旧 build 目录记录了 x86_64 的工具路径，必须删除
```

另外确认终端没有勾选“使用 Rosetta 打开”。CMakeLists 在检测到 Rosetta 时会在配置阶段直接报错并给出提示。

### 构建并运行

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
./build/I_HAVE_A_DREAM          # macOS / Linux
.\build\I_HAVE_A_DREAM.exe       # Windows
```

之后改完代码只需要重新执行 `cmake --build build` 再运行。构建出错时，先 `rm -rf build` 再从配置那一步重来。

### 运行测试

测试默认不编译，需要打开 `ENABLE_TESTS`：

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug -DENABLE_TESTS=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

只跑某一组测试，例如：`ctest --test-dir build -R StateMachineTest`。

### 运行docker镜像

如果只是想快速构建并运行项目，可以直接使用 Docker。这样不需要在本机手动配置 CMake、raylib 或 Linux 图形环境。

首先确保已经安装 Docker Desktop 或 Docker Engine。

在项目根目录下运行：

```bash
docker compose up --build
```

构建完成后，在浏览器中打开：

```
http://localhost:6080/vnc.html?autoconnect=true&resize=scale
```

#### 创建一个branch，先：
- git switch main
- git pull origin main
- git fetch

- 再，git switch -c

#### 然后在你push之前，做一个检查：

- git log --oneline main..（你的branch，例：feature/player）
##### 还有，push前，pull一下确保和main一致
