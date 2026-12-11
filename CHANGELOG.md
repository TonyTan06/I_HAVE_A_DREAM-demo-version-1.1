# 更新日志

本文档记录 `I_HAVE_A_DREAM-demo-version-1.0` 的主要功能变化。

项目目前尚未创建正式的 Git Tag 或 GitHub Release，因此现阶段按照日期和开发阶段整理。
较早的条目记录当时的实现；当前代码结构以最近的条目为准。

## 待办事项

### 等待素材和设计（下一步）

- 地图设计方案
- 地图素材
- 人物动画
- 敌人动画

以上给出后，再开始做第一个演示关卡（可选方案：关卡用 JSON 文件描述，由 `LevelLoader` 读取；地图用 Tiled 编辑后导出）。

### 等演示关卡出来后再做的状态改动

- 训练场景：返回主菜单时重置关卡，再次进入训练从头开始（`Scene` 增加 `resetLevel()`）。
- 正式关卡：返回主菜单时要保存当前关卡进度，确认页"返回主菜单？/ 进度不会自动保存。"的文字要随之修改（训练场景和正式关卡可以用不同的说明文字）。

## 2026-12-11：确认页、记住全屏、注释清理

### 新增

- 通用确认页 `UIPage::Confirm`（`engine/confirm_menu.h`）：`是 / 否` 两个按钮左右并排，打开时默认选中 `否`，`Esc` 等于 `否`。只能叠在暂停菜单或死亡页面上。页面只显示调用方传入的标题和说明（语言 key），要确认的动作由 `GameEngine` 的 `ConfirmRequest` 记下，选 `是` 后执行。
- 暂停菜单的 `MAIN MENU`、`SAVE & QUIT` 和死亡页面的 `SAVE & QUIT` 现在都先弹出确认页。确认保存并退出但保存失败时，回到原页面并显示保存失败。
- 语言文件新增 `confirm` 分组（`confirm.yes`、`confirm.no`、标题、说明和提示）。
- 全屏设置写入 `settings.json`（`GameSettings::fullscreen`），设置页切换后立即保存，下次启动自动恢复。

### 调整

- `SettingsStore::load()` 每个字段单独读取，缺少或类型错误的字段只影响它自己；旧的只有 `language` 的 `settings.json` 继续可用。以后加音量、按键等设置时，按 `settings_store.h` 注释里的三步添加。
- 打开死亡页面的条件改为 `GameEngine::shouldOpenDefeatPage()`：检查整个页面栈里有没有死亡页面，死亡页面上叠着确认页时不会被重新打开。

### 清理

- `engine/game_event.h` 的注释不再提已删除的 `GameState`，改为对比 `AppState / LevelState`。
- `tests/state_machine_test.cpp` 里沿用旧名字的别名 `GameStateManager / GameState` 改为 `TestStateMachine / AppState`。

## 2026-12-11：语言配置（中文 / 英文）

### 新增

- 语言文件夹 `lang/`：`en.json`（英文）和 `zh.json`（中文）。所有界面文字改为语言 key（例如 `pause.resume`），文字只写在语言文件里。构建时 `lang/` 和 `assets/` 一样复制到可执行文件旁边。
- `localization/localization.h`：读取 `lang/<code>.json`，嵌套分组展平成 `分组.key`；查找顺序为当前语言 → 英文 → key 本身。
- `rendering/ui_text.h`：所有 UI 文字的绘制入口，按 key 取文字并用像素字体 Fusion Pixel 12px（`assets/fonts/`，OFL 许可）绘制；字号对齐到 12 的整数倍保证清晰；字体只生成所有语言文件里用到的字。
- `systems/settings_store.h`：`settings.json`（和存档同一目录）记住玩家选的语言。第一次启动的默认语言是 `GameConfig::DEFAULT_LANGUAGE`（`zh`）。
- 设置页新增 `LANGUAGE / 语言` 选项，在 `lang/` 里的语言之间循环切换，立即生效并写入 `settings.json`。
- 新依赖 nlohmann/json 3.12.0（FetchContent 下载，或放在 `third_party/nlohmann_json`）。

### 调整

- `Scene::draw()` 改为 `draw(const UiText&)`；主页面、暂停菜单、设置页、死亡页面的 `draw()` 都接收 `UiText`。
- 主页面、暂停菜单、死亡页面的提示信息改为保存语言 key（例如 `getVisibleFeedback()` 返回 `main_menu.level_select_coming_soon`）。
- 测试 `ProjectLanguageFilesHaveSameKeysAsEnglish` 检查每个语言文件的 key 和 `en.json` 完全一致。

### 修复

- 像素字体发糊：raylib 的字号是行高（ascent - descent），这款字体行高是字大小的 16/12 倍，按 12 加载时字形被缩成 9 像素。现在按 `UiText::FONT_LOAD_SIZE = 16` 加载，字形正好落在 12×12 像素格上，绘制时只做整数倍放大（字高 12、24、36、48）。换字体时需要按新字体重新计算。

## 2026-12-11：UIPage 页面状态

### 新增

- `UIPage`（`None`、`MainMenu`、`PauseMenu`、`Settings`、`Results`、`Defeat`）和页面栈 `UIPageStack`（`engine/ui_page_stack.h`）：根页面替换整个栈，设置页叠在主页面或暂停菜单上，返回时回到原页面；最上层页面变化时通知监听者。`Results` 只预留枚举和规则。
- 共用设置页 `SettingsMenu`（`engine/settings_menu.h`），替换主页面的 Options 子页和暂停菜单的 Settings 子页。
- 暂停菜单新增 `MAIN MENU`：`InGame → MainMenu`，入口为 `GameEngine::returnToMainMenu()`，以后的确认、存档提示在这里扩展。
- `PauseFollowsPages`（`engine/page_pause_sync.h`）：页面栈中有暂停菜单时请求 `PauseReason::PauseMenu`，否则解除。

### 调整

- 主页面按钮 `OPTIONS` 改名 `SETTINGS`。
- `GameEngine` 删除 `defeatMenuOpen_`，改为按当前页面更新和绘制；`shouldUpdateScene()` 增加当前页面参数，打开任何页面时场景都不推进。

## 2026-12-08：主页面

### 新增

- 主页面 `MainMenu`（`engine/main_menu.h`）：启动后进入 `AppState::MainMenu`，标题 `I Have A Dream`，按钮 `SELECT LEVEL`（暂无后续，只显示提示）、`TRAINING`（进入测试场景）、`OPTIONS`（全屏开关、返回）、`QUIT GAME`。
- 背景图占位：有 `assets/main_menu_background.png` 时显示图片，否则画渐变占位背景并标注路径。

### 调整

- `GameEngine` 启动流程从 `Booting → Loading → InGame` 改为 `Booting → MainMenu`，点 `TRAINING` 后才 `Loading → InGame` 并加载场景。

## 2026-12-08：实体状态、敌人与死亡页面

### 新增

- `MovementState`（`Grounded`、`Rising`、`Falling`）替换 `Character::isGrounded_`，由竖直速度推导。
- `LifeState`（`Alive`、`Dying`、`Dead`）：血量归零先进入死亡演出，主角 1 秒、敌人 0.5 秒（暂定）。死亡演出中不能行动、不能被选为目标。
- `ActionState`（`None`、`Attacking`、`Blocking`、`Dodging`、`Hurt`）替换 `Player::isDefending_`、`isDodging_`，动作互斥，所有动作计时都在角色自己身上。攻击持续 0.15 秒，敌人受击硬直 0.3 秒。
- `Character::isInvulnerable()`：闪避或受击硬直期间无敌，攻击和子弹都会穿过。
- 死亡页面 `DefeatMenu`：主角死亡演出结束后弹出，`CONTINUE` 暂时回到出生点重开，`SAVE & QUIT` 保存后退出；不能用 `Esc` 关闭。
- `Scene` 接口新增 `isDefeated()`、`restartLevel()`；`GameScene::restartLevel()` 复活主角并重新布置敌人。
- 测试场景加入 `MeleeEnemy`（左，每 0.1 秒近战，用于测试受击硬直）和 `RangedEnemy`（右，每 2 秒远程，子弹飞 250 像素），都是 3 滴血、站着不动。

### 调整

- 主角死亡后不再当帧自动复活：进入 Dying 时发 `PlayerDied`，进入 Dead 时发 `LevelFailed`，关卡切到 `Defeat`。
- 死亡后保存时写入出生点位置和基础生命，避免以后读档直接死亡。
- 近战和远程改为按住连续攻击：输入字段改名为 `meleeAttackHeld`、`rangedAttackHeld`。
- 防御与闪避互斥：防御中按闪避立刻闪避；闪避结束后按住防御直接进入防御；攻击的 0.15 秒内不能防御，闪避中不能攻击。
- 删除 `GameScene` 的刀光计时器，刀光改为读取角色的近战 `Attacking` 状态，敌人挥刀也会显示。
- `EnemyAIState` 改为【以后】，等敌人行为确定后再做。
- 主角远程攻击距离从 240 提高到 720 像素。删除 `GameWorld` 的 500 像素弹道上限，子弹飞行距离只由发射者的远程攻击距离决定。
- 敌人远程攻击只要索敌范围内有目标就会开火，远程攻击距离只决定子弹飞多远。

## 2026-09-16：GameState、GameEvent 与帧反馈

### 新增

- 保留八个高层 `GameState`；`GameEngine` 持有唯一的 `GameStateManager`，从 `Booting` 开始，并通过 `transitionTo()` 切换加载、游玩、暂停、继续和退出状态。`GameStateChangedEvent` 继续向监听者提供切换前后的状态。
- 新增 `GameEvent` 枚举，定义玩家死亡与复活、关卡、Boss 和游戏完成等一次性全局事件；当前只有 `PlayerDied` 和 `PlayerRespawned` 会真实产生。
- `GameWorldFrameResult` 新增 `std::vector<GameEvent> events`。玩家死亡并在同一帧复活时，按实际顺序返回 `PlayerDied`、`PlayerRespawned`；普通帧不产生全局事件。
- 补充 `GameEvent` 枚举、死亡／复活事件顺序和普通帧无事件测试。

### 调整

- `GameScene::updateWithInput()` 保留视觉计时和 `GameWorld::update()` 调用；新增 private `handleFrameResult()` 处理近战特效与伤害文字。全局 `events` 目前没有实际消费者，场景暂不处理。
- 保留 `CombatSystem::AttackResult`、`PlayerActionFrameResult` 和 `GameWorldFrameResult::DamageEvent` 的局部结果职责；只整理相关注释，未引入 EventBus，也未改变 `GameStateManager` 的监听机制。

## 2026-09-15：输入、实体、Systems 与 GameWorld V1 迁移

### 输入与实体

- 新增 `KeyBinding`、`KeyboardBindings`、`GamepadBindings` 和 `InputBindings`。键盘默认使用 `A/←`、`D/→`、空格、`J`、`K`、`U`、`L`；手柄默认将跳跃、近战、远程和闪避绑定到右侧面键的下、左、上、右，防御绑定到左肩键。
- `PlayerController` 通过长期存在的 `InputBindings` 引用读取键位。第一版只读取手柄 0：左摇杆 X 轴使用 `0.2F` deadzone，并与 D-Pad 左右合并移动；未连接手柄时安全返回空输入。键盘与手柄的七个设备无关动作继续按字段 OR 合并，保留 Held／Pressed 语义。
- 删除旧的 `MeleeEnemy`、`RangedEnemy`、`HybridEnemy` 及固定敌人测试；敌人种类尚未确定，运行时敌人列表允许为空。`Character`、`Player`、`PlayerShadow` 的更新统一接收 `worldGravity`，不恢复旧攻击伤害和最大生命 API。
- `PlayerShadow` 在生成时复制玩家的近战、远程和防御范围；旧 Shadow 技能输入与尚未实现的历史攻击回放未接入当前七动作输入。

### Gameplay 与场景

- 新增 `GameWorld`，持有 Player、出生点、ShadowManager、PlayerActionSystem、CombatSystem、ProjectileSystem、PlatformSystem、主地面和空的 `std::vector<std::unique_ptr<Enemy>>`。`WORLD_GRAVITY = 980.0F` 由 GameWorld 传给角色和 Shadow 更新。
- 将玩家动作、物理与落地、友方弹道、战斗判定、弹道结算、Shadow 生命周期和 prototype 复活迁入 `GameWorld::update()`。`GameScene` 只负责输入、绘制顺序、视觉反馈与存档，并保留可注入输入的 `updateWithInput()`。
- `CombatSystem` 使用当前基础 `Enemy&` 和角色攻击 API；近战与防御范围直接读取攻击者和 Player 属性，移除系统内重复范围字段及双参数构造。`ProjectileSystem` 按当前 `Character::takeDamage()` 结算一次有效受击。
- Player 死亡后恢复当前基础生命及动作状态，在出生点落地，并通过 `ProjectileSystem::clear()` 和 `ShadowManager::reset()` 清除上一条生命的弹道、影子和记录状态。
- `GameScene::save()` 从 GameWorld 的 Player 读取位置、生命和朝向；快照中等级、经验和金币仍为存档格式默认值，当前 Player 已没有这些属性。

### Rendering 与构建验证

- `CharacterRenderer` 拆分为 `drawPlayer()`、`drawShadow()`、`drawEnemy()`，移除旧固定敌人视图和 `CharacterEffectView`；敌人刀刃绘制统一为 `drawEnemyBlade()`。HUD 不再接收无用的 Player 参数；`PlayerSpriteRenderer` 与伤害文字视图保持原有职责。
- 使用独立的 `build-arm64/` 重新配置并构建 Apple Silicon 产物，避免旧 `build/` 中的 x86_64 CMake/Ninja 缓存；未通过修改 gameplay 源码或关闭 `-Werror` 解决架构问题。
- 将测试迁移到当前实体、输入、Systems、GameWorld 和 GameScene API，移除依赖已删除敌人类型的测试。2026-09-16 的完整 arm64 构建成功，最新 `ctest` 为 **74/74 通过**。

## 2026-08-03：游戏流程状态

### 新增

- 新增 `GameState`，统一描述启动、菜单、加载、游玩、暂停、胜利、失败和退出等高层游戏流程状态。
- 新增 `GameStateManager` 与 `GameStateChangedEvent`；状态实际变化时会向监听者发送前后状态，供后续音乐、UI 和场景管理系统订阅。
- `GameEngine` 现在可查询全局游戏状态；当前启动流程会依次标记为 `Booting → Loading → Playing → Exiting`。
- 补充状态切换、重复状态过滤、多监听者、取消监听和空监听者校验测试。
- 新增 `Esc` 暂停菜单，提供继续游戏、设置、保存、保存并退出四个选项；支持键盘和鼠标操作。
- 设置页新增窗口与全屏切换；菜单保持 `Paused` 状态，不额外污染全局状态枚举。
- 新增版本化玩家存档快照，保存位置、生命、等级、经验、金币和朝向；存档先写临时文件再安全替换正式文件。
- 存档默认写入各平台用户数据目录；保存失败时会保留暂停菜单，“保存并退出”不会绕过失败直接关闭游戏。
- 补充暂停菜单导航、嵌套状态事件、存档写入替换、失败保护和 `GameScene` 快照集成测试。
- 新增 `PlayerActionSystem`，集中解释设备无关操作，并控制玩家与技能 1 影子的移动、跳跃、攻击、防御和闪避。
- 补充动作方向冲突、防御抑制攻击、闪避、影子同步和技能 2 同帧交换顺序测试。

### 调整

- raylib 的默认 `Esc` 退出键已关闭；窗口关闭按钮仍可正常退出。
- `Paused` 状态下不再更新游戏场景，仅绘制冻结画面和暂停菜单覆盖层。
- 项目自有 `src/` 与 `tests/` 不再使用 C++ lambda；局部逻辑改为具名成员 helper、静态 helper 或具名回调 helper，并保持原有回调生命周期与状态派发顺序。
- `PlayerInputState` 拆分为独立的输入数据对象；`PlayerController` 只负责设备采集和多设备状态合并。
- 删除 `Player::applyInput()` 与 `PlayerShadow::applyInput()`；角色实体不再引用输入控制器、输入状态或按键方向类型。
- `GameScene::update()` 拆分为十个具名帧阶段；主更新只保留动作、物理、表现、战斗、弹道、生命周期和奖励的顺序编排。
- 新增 `GameScene::updateWithInput()`，让其他控制器、AI、回放和测试可以直接提交 `PlayerInputState` 并复用同一帧管线。
- 远程敌人的索敌、转向和攻击冷却判定下沉到 `CombatSystem`；场景只保留关卡相关的弹道参数与生成工作。
- 补充场景输入同帧进入物理、玩家边界限制，以及远程敌人目标与冷却行为测试。

## 2026-07-23：玩家双帧测试素材

### 新增

- 接入 `assets/移动.png` 玩家测试素材；图片按竖直方向均分为两张 `96×128px` 帧，第一帧用于站立，第二帧用于水平移动。
- 新增 `PlayerSpriteRenderer`，统一负责玩家纹理的加载、上下帧裁切、左右朝向翻转，以及玩家、影子和记录点模型的绘制。
- 构建主程序后会将 `assets/` 自动复制到可执行文件目录，支持从项目根目录或 `build/` 目录启动。

### 调整

- 玩家和影子的显示尺寸及碰撞箱改为素材单帧尺寸 `96×128px`；敌人继续保持原有 `32×48px`。
- `Character` 改为保存每个实体自己的碰撞箱尺寸；平台支撑、近战、防御、弹道出生点、血条和冷却条均读取对应实体的实际尺寸。
- 玩家仅在产生水平移动输入或闪避时显示行走姿势；站立、跳跃但没有水平输入，以及左右输入互相抵消时显示站立姿势。
- 影子与记录点模型复用玩家素材；影子仍保留红色碰撞箱和绿色存在时间条。

## 2026-07-13：场景、可控玩家与影子实体

### 新增

- 新增 `ProjectileSystem`，统一管理弹道生成、移动、阵营过滤、命中伤害、拦截、销毁与绘制；`Scene` 仅提交发射参数和目标列表。系统预留额外穿透次数及已命中目标记录，方便后续扩展穿透类弹道技能。
- 新增 `ShadowManager`，只管理影子记录点、累计水平移动、生成、重力落地、持续时间、销毁，以及记录点和影子状态条绘制。
- 新增 `CombatSystem`，统一管理敌军最近目标选择、近战攻击框、命中检测、玩家防御，以及玩家、敌军和影子之间的近战伤害结算。
- 新增 `PlayerController` 和设备无关的 `PlayerInputState`，统一检测玩家输入；当前接入键盘，并提供多设备状态合并接口，为后续手柄等输入设备预留扩展位置。
- 新增 `PlatformSystem`，管理单向平台的绘制、顶部落地和走出边缘后的下落；角色可以从平台下方跳过并从上方落在平台上。
- `PlayerShadow` 自己保存影子技能状态；当前默认启用技能 1，测试阶段可按数字键 `1` 立即切换场上影子，`PlayerActionSystem` 会让技能 1 同步玩家的移动、跳跃、近战、远程、防御和闪避动作。
- 新增影子技能 2：场上存在影子时按数字键 `2`，玩家与影子立即交换位置、竖直速度和落地状态，随后自动切回技能 1；技能冷却 `10 秒`，影子背向显示与闪避一致的绿色竖直冷却条。
- 敌军新增等级与按兵种读取的经验奖励；当前近战兵和远程兵均可在构造时指定等级，击杀经验统一使用 `f(x) = 5x`，其中 `x` 为敌军等级。
- 新增 `Scene`，集中管理平台、玩家输入、更新与 raylib 绘制流程。
- 新增横版平台与可控玩家：`A/D` 或方向键移动，空格二段跳。
- 新增 `PlayerShadow`：玩家相对记录点横向移动 `300px` 后生成，最多同时存在一个。
- 影子在记录点生成，最多存在 `10 秒`；到期后消失，并记录玩家当前位置开始下一轮。
- 影子复制玩家生成瞬间的移动、防御、攻击、攻速、护盾、跳跃与重力属性，但没有血量。
- 新增友方、敌方和中立三种阵营；技能 1 影子使用友方阵营。
- 玩家最大生命设为 `10`、攻击伤害设为 `5`；按 `J` 在碰撞箱重叠时攻击影子。
- 玩家新增黑色眼睛以表示朝向；`J` 攻击改为朝向正前方 `16px` 的近战判定，并显示持续 `0.15 秒` 的白色刀刃特效。
- `Character` 新增可覆写的 `rangedAttack()` 远程攻击框架，暂不规定具体表现与数值。
- `Player` 实现远程攻击：按 `K` 发射半径 `4px` 的橙色圆形子弹，速度 `300px/s`、最远 `500px`，攻击间隔为 `0.75 秒`。
- 玩家新增 `U` 防御：按住时朝当前方向显示常亮的 `#FFDEAD` 刀刃特效，并在正前方 `8px` 建立防御判定，可抵挡一次敌方近战或子弹攻击；成功后进入 `2 秒` 冷却，防御期间不能攻击。
- 玩家新增 `L` 闪避：沿移动方向在 `0.2 秒` 内移动当前移速一秒的距离，闪避期间穿透敌方近战和子弹；冷却 `5 秒`，背向显示会逐渐填满的绿色竖直冷却条。
- 新增 `MeleeEnemy` 与 `RangedEnemy`：均暂时复制玩家战斗属性、左向生成于平台右侧；近战兵位于远程兵左侧 `100px`，攻速分别为 `2.0` 与 `1.25` 次/秒。敌人死亡后在原地进入 `5 秒` 复活倒计时，期间身体变浅、头顶显示黄色进度条，结束时满血复活。
- 敌人会在非同阵营目标进入 `300px` 横向范围后攻击；远程兵发射高饱和红色子弹。弹道命中第一个可伤害的非同阵营单位后销毁，同阵营单位直接穿过。
- 近战兵改为无视索敌持续按 `2 次/秒` 挥刀；挥刀时显示左向的 `#FFB6C1` 刀刃特效，只有攻击框内存在非同阵营目标时才造成伤害。
- 敌军复活倒计时期间不再属于玩家近战的有效目标，不会显示虚假的命中伤害数字。
- 玩家死亡后会立即在出生点满血复活；玩家头顶新增绿色血条，近战与远程敌人头顶新增红色血条。
- 屏幕左侧新增等级与经验 HUD，显示当前等级及“当前经验 / 升级所需经验”；击杀经验由具体敌军按等级提供，敌人复活后可再次结算。
- 玩家初始经验值调整为 `0`。
- 影子支持重力与落地检测，并显示透明浅红填充、红色边框的碰撞箱。
- 影子头顶显示绿色存在时间条，并保留实体平台碰撞箱显示。
- 新增记录点预览模型：灰蓝半透明轮廓会在记录点等待，并在影子生成时被实体影子替换。
- 新增 `scene_test.cpp` 与 `player_shadow_test.cpp`，并将场景和影子代码纳入测试构建。

### 调整

- 补充 Enemy 公共朝向、PlayerShadow 技能、ShadowManager 距离与生命周期，以及 Scene UI 辅助函数的中文职责和变量注释。
- 敌军朝向状态与面向目标逻辑统一上移至 `Enemy` 基类，`MeleeEnemy` 和 `RangedEnemy` 删除重复的朝向成员与函数实现。
- 弹道、玩家近战和影子近战的伤害数字状态统一通过 Scene 的 `showDamageText()` 设置，不再重复写入伤害值、显示时间和文本坐标。
- 玩家闪避与影子技能 2 的背向绿色竖直冷却条统一使用 Scene 的同一个 UI 绘制函数，分别传入实体与冷却进度调用。
- 影子生成距离累计中，普通水平移动按 `100%` 记录，闪避实际移动的部分只按 `33%` 记录。
- 影子取消血量与受伤机制，不再显示生命条，不属于敌军索敌或任何弹道的受击目标；技能 1 下影子与玩家同阵营，其近战和远程攻击只参与友方对敌军的伤害结算。
- 近战兵的目标检测范围设为自身水平距离 `150px`，检测到玩家后会面向目标；蓝色眼睛、近战攻击框和粉色刀刃特效同步朝向。无目标时仍按原规则持续挥刀。
- 在近战兵和远程兵出生坐标上方分别生成一块 `100 × 5px` 平台，平台顶面离地 `60px`，玩家、影子和敌军实体均可站立。
- 平台与游戏窗口宽度由 `800px` 加长至 `1200px`，窗口高度保持 `450px`；远程兵继续生成在原坐标 `x=768`，近战兵继续生成在其左侧 `100px`，不会跟随平台右边缘移动。
- 玩家同时按住左右移动键时，水平输入会互相抵消；玩家停止移动并保留此前朝向，冲突状态下触发闪避也会沿此前朝向移动。
- 远程敌军会朝向当前最近的玩家或影子目标；敌军眼睛、子弹出生侧和飞行方向共用同一朝向，目标移动到敌军右侧时会改为向右发射。
- `PlayerController` 创建和合并输入状态时改为按字段名逐项赋值，避免 `PlayerInputState` 后续插入新成员导致聚合初始化值静默错位。
- Scene 新增统一的 `makeCharacterHitbox()`，玩家、近战兵和远程兵提交给弹道系统的碰撞箱不再分别重复计算；共用尺寸常量更名为 `CHARACTER_WIDTH` 和 `CHARACTER_HEIGHT`。
- 影子生成阈值改为累计横向实际移动距离；折返与跳跃时的 x 轴移动同样计入 `300px` 阈值。
- VS Code Debug 配置改用独立的 Ninja 构建目录，避免旧构建生成器冲突。

## 未发布

- 完善敌人 AI：巡逻、玩家检测、追踪和攻击。
- 为敌人掉落表补充实际掉落数量计算。
- 在 `Item` 基类之上实现武器、装备和消耗品。
- 创建游戏场景管理系统，并逐步接入输入、动画和资源管理。

## 2026-07-01：raylib 图形窗口与调试配置 (feature/scene)

### 新增

- 将 raylib 源码加入项目的 `external/raylib` 目录。
- 在 CMake 中通过 `add_subdirectory(external/raylib)` 构建 raylib。
- 将主程序与 `raylib` 和现有 `game_domain` 游戏逻辑库链接。
- 在 `main.cpp` 中创建尺寸为 `800 × 450` 的游戏窗口。
- 新增以 `WindowShouldClose()` 为退出条件的基础游戏循环。
- 将目标帧率设置为 `60 FPS`。
- 新增基础绘制流程：`BeginDrawing()`、清理背景、绘制文字和 `EndDrawing()`。
- 新增 macOS LLDB 和 Windows MSVC 调试配置。
- 新增 CMake Debug 配置与构建任务，按 F5 时自动完成配置和编译。

### 调整

- 关闭 raylib 自带示例和游戏构建，缩短项目编译时间。
- 为 macOS 补充 IOKit、Cocoa 和 OpenGL 框架链接。
- 调试构建时关闭尚未配置完整的测试目标，避免缺少测试文件导致 CMake 配置终止。
- 将控制台 `hello world` 程序替换为可显示 `Hello raylib!` 的图形窗口。

### GitHub

- 当前改动位于 `feature/scene` 分支，尚未提交对应的 Pull Request。

## 2026-06-30：敌人与物品系统

### 新增

- 新增继承自 `Character` 的 `Enemy` 通用敌人类。
- 新增检测范围、攻击范围、经验奖励、仇恨状态和攻击冷却。
- 新增 `LootItem` 掉落表与随机掉落判定 `dropLoot()`。
- 新增 `Item` 物品基类，保存名称、稀有度和基础价格。
- 新增八个稀有度：普通、优良、稀有、史诗、传说、神话、特殊、独特。
- 新增稀有度价格倍率，售价按“基础价格 × 稀有度倍率”计算。
- 将敌人与物品源码加入 CMake 构建目标。

### 调整

- 将 `Character` 的移动、攻击、攻速和跳跃等默认值改为中性初始值，由具体角色设置。
- 默认生命值和最大生命值设为 `1.0F`，避免角色创建后立即死亡。
- 扩展 `Enemy::update()`，为后续 AI 行为预留统一入口。

### GitHub

- [PR #14：调整 Character 通用参数](https://github.com/TonyTan06/I_HAVE_A_DREAM-demo-version-1.0/pull/14)
- [PR #15：更新 Enemy 通用代码](https://github.com/TonyTan06/I_HAVE_A_DREAM-demo-version-1.0/pull/15)
- [提交：创建敌人通用配置，创建物品类](https://github.com/TonyTan06/I_HAVE_A_DREAM-demo-version-1.0/commit/66ca4d242b1636e3fa9f9b43d47f4676c9037c9e)

## 2026-06-27：重力、构建与文档

### 新增

- 新增基础重力 `BASE_GRAVITY = 980.0F`。
- 新增角色重力倍率 `gravityScale_` 及其读写接口。
- 将角色状态更新统一为 `update(float deltaTime)`。
- 玩家默认使用 `1.0F` 重力倍率，即 `1g`。

### 调整

- 使用 CMake 统一编译各个源文件。
- 调整 VS Code 构建和调试配置，避免只编译当前文件。
- 更新世界观说明，并精简尚未确定的玩法内容。

### GitHub

- [PR #9：更新所有 Character 的重力](https://github.com/TonyTan06/I_HAVE_A_DREAM-demo-version-1.0/pull/9)
- [PR #11：添加背景和玩法说明](https://github.com/TonyTan06/I_HAVE_A_DREAM-demo-version-1.0/pull/11)
- [PR #12：修复/删除配置](https://github.com/TonyTan06/I_HAVE_A_DREAM-demo-version-1.0/pull/12)
- [PR #13：精简 README 核心玩法细节](https://github.com/TonyTan06/I_HAVE_A_DREAM-demo-version-1.0/pull/13)

## 2026-06-23 至 2026-06-24：角色与玩家系统

### 新增

- 新增 `Character` 通用角色类及移动、跳跃、受伤、治疗、攻击、存活检测和更新接口。
- 新增继承自 `Character` 的 `Player` 玩家类。
- 新增二段跳、金币、经验和等级系统。
- 升级所需经验采用 `10 × (等级 + 等级 × ln(等级))`。

### GitHub

- [PR #3：添加角色人物通用文件](https://github.com/TonyTan06/I_HAVE_A_DREAM-demo-version-1.0/pull/3)
- [PR #4：新增主角代码](https://github.com/TonyTan06/I_HAVE_A_DREAM-demo-version-1.0/pull/4)
- [PR #8：新增主角金币和经验](https://github.com/TonyTan06/I_HAVE_A_DREAM-demo-version-1.0/pull/8)

## 2026-06-22：项目初始化

### 新增

- 创建 C++ 项目和基础 `main.cpp`。
- 新增 CMake、Player、GitHub Actions CI、VS Code 调试配置和 `.gitignore`。
- 将编译产物从 `src` 移至独立的 `build` 目录。

### GitHub

- [PR #1：初始化项目文件](https://github.com/TonyTan06/I_HAVE_A_DREAM-demo-version-1.0/pull/1)
- [PR #2：添加 Player、CMake 和 CI](https://github.com/TonyTan06/I_HAVE_A_DREAM-demo-version-1.0/pull/2)

[项目仓库](https://github.com/TonyTan06/I_HAVE_A_DREAM-demo-version-1.0)
