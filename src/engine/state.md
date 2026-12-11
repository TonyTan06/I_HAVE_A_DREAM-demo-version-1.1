# 游戏状态设计

每节标题后的标记表示计划在哪一步实现：

- 【引擎层 PR】：已实现（StateMachine<T>、AppState、PauseController、LevelState）
- 【实体 PR】：已实现（MovementState、LifeState、ActionState，以及受击无敌）
- 【主菜单】：已实现（AppState::MainMenu 接入主页面）
- 【UIPage】：已实现（UIPage + UIPageStack 统一管理所有页面）
- 【语言】：已实现（当前语言 + settings.json，不是状态机）
- 【以后】：等对应功能出现时再实现

## 当前进度（2026-12-11）

### 已完成

1. 引擎层
   - `engine/state_machine.h`：通用 StateMachine<T>，带转换规则和状态变化监听。
   - `engine/app_state.h`：AppState 由 GameEngine 拥有。启动流程为 Booting → MainMenu → Loading → InGame → Exiting。
   - `engine/pause_controller.*`：按 PauseReason 管理暂停，暂停期间 AppState 和 LevelState 保持不变。
   - Esc 和窗口失焦都会弹出暂停菜单（失焦暂时按 PauseMenu 处理，WindowFocusLost 只是预留）。
   - `scenes/level_state.h`：LevelState 由 GameScene 拥有，`startLevel()` 进入 InProgress，只有 InProgress 时才推进世界。
   - 旧的 GameState / GameStateManager 已删除（`engine/game_event.h` 的注释和 `state_machine_test` 里的旧别名也已清理）。
2. 实体层
   - `entities/life_state.h`：Alive → Dying → Dead → Alive。主角死亡演出 1 秒，敌人 0.5 秒。
   - `entities/movement_state.h`：Grounded / Rising / Falling，由物理每帧推导。
   - `entities/action_state.h`：None / Attacking / Blocking / Dodging / Hurt，转换规则见下文表格。
   - 所有动作计时都在角色自己身上，场景层的刀光计时已移除。
   - 按住攻击自动连发（近战、远程都是）；闪避有冷却且必须重新按下；闪避可打断防御；闪避中按住防御，结束后直接防御；按住防御冷却好自动防御。
   - 闪避、受击硬直期间无敌（`Character::isInvulnerable()`）。敌人受击硬直 0.3 秒；主角只有 1 滴血，不进入 Hurt。
3. 死亡页面（`engine/defeat_menu.*`）
   - 主角进入 Dead → GameWorld 发出 LevelFailed → LevelState 变为 Defeat → GameEngine 弹出死亡页面，不能用 Esc 关闭。
   - 继续：暂时调用 `Scene::restartLevel()` 回出生点重开本关（Defeat → Preparing → InProgress）。
   - 保存并退出：与暂停菜单的 SAVE & QUIT 相同。
4. 主菜单（`engine/main_menu.*`）
   - 启动后 AppState 进入 MainMenu。SELECT LEVEL（占位，提示 coming soon）、TRAINING（MainMenu → Loading → InGame，进入测试场景）、SETTINGS（全屏、语言）、QUIT。
   - 主菜单不响应暂停。
5. UIPage（`engine/ui_page.h`、`engine/ui_page_stack.*`）
   - GameEngine 拥有一个页面栈，主菜单、暂停菜单、设置、死亡页面都由它管理；栈为空（UIPage::None）表示正在游玩。
   - 设置页抽成共用的 `engine/settings_menu.*`，从主菜单或暂停菜单进入，返回原页面。
   - 暂停跟随页面栈（`engine/page_pause_sync.h`）：栈里有暂停菜单时请求 PauseReason::PauseMenu，否则解除，不再手动 request / release。
   - 暂停菜单新增 MAIN MENU：确认后 InGame → MainMenu，入口是 `GameEngine::returnToMainMenu()`。
   - 只有游玩中且没有打开任何页面时场景才推进（死亡页面不请求暂停，但同样不推进）。
6. 语言配置（`localization/localization.*`、`rendering/ui_text.*`、`systems/settings_store.*`、`lang/*.json`）
   - 所有页面和 HUD 的文字改为语言 key，中文、英文两个语言文件；找不到的 key 先用英文，再显示 key 本身。
   - 当前语言不是状态机，只是 `GameEngine` 拥有的一个 `Localization`；切换语言不影响 AppState、暂停和页面栈，也不需要转换规则。
   - 设置页新增 LANGUAGE：在 `lang/` 里的语言之间循环，立即生效。
   - 玩家设置 `GameSettings`（`language`、`fullscreen`）由 `GameEngine` 拥有，启动时从 `settings.json` 读取，改动后立即写回；第一次启动用 `GameConfig::DEFAULT_LANGUAGE`（zh）、窗口模式。
   - 字体（Fusion Pixel 12px）按 16 加载才清晰，见 `ui_text.h` 的 `FONT_LOAD_SIZE` 注释。
7. 设置项状态（`systems/settings_store.*`）
   - 全屏写进 `GameSettings::fullscreen` 和 `settings.json`：窗口创建后 `applyWindowSettings()` 按设置切换，设置页切换全屏后立即写回，重启后保持。
   - 每个字段单独读取，缺字段或类型不对只影响该字段（旧的只有 `language` 的 settings.json 仍可用）。以后加音量、按键：`GameSettings` 加字段 → `settings_store.cpp` 的 `SETTINGS_KEYS`、`load()`、`save()` 各加一行 → 加测试。
8. 确认页 UIPage::Confirm（`engine/confirm_menu.*`）
   - 通用"是 / 否"页面，只能叠在 PauseMenu 或 Defeat 上；Esc = 否，回到下面的页面。打开时默认选中"否"，防止误按。
   - 页面只显示调用方传入的标题和说明（语言 key），返回 Yes / No；要确认的动作由 GameEngine 的 `ConfirmRequest` 记下（目前有 ReturnToMainMenu、SaveAndExit），选"是"后在 `runConfirmedRequest()` 执行。
   - 暂停菜单的 MAIN MENU、SAVE & QUIT 和死亡页面的 SAVE & QUIT 都先弹确认页。保存失败时回到原页面并显示保存失败。
   - 死亡页面上叠着确认页时不会重复弹出死亡页面（`GameEngine::shouldOpenDefeatPage()` 检查整个栈）；暂停菜单的确认页打开时死亡，仍由死亡页面替换整个栈。
9. 测试场景（只是测试用，不是正式关卡）：一个近战敌人、一个远程敌人，带血条、冷却显示和 5 秒回血。

### 已有接口但还没真正用上

- LevelState::Victory：转换规则已写好，GameScene 收到 GameEvent::LevelCompleted 会进入 Victory，但目前没有任何地方发出 LevelCompleted（胜利条件未定）。
- AppState：InGame → Loading 的转换规则已允许，但目前没有"切换关卡"的入口。
- UIPage::Results：枚举和规则已加（根页面、不能用 Esc 关闭），还没有页面，GameEngine 遇到它时不更新、不绘制。
- 返回主菜单 `GameEngine::returnToMainMenu()`：确认后返回、不存档，场景保持原样，再次进入训练会接着上次的进度。
- PauseReason::WindowFocusLost、PauseReason::SystemDialog：枚举已预留，还没有地方请求。
- `ConfirmRequest`：目前只有返回主菜单和保存并退出两种，以后有新的需要确认的操作（例如覆盖存档）时加一项即可。
- LifeState::Dead → Alive：只在重开关卡时用于复活主角，还没有独立的复活流程（Respawning）。
- ActionState::Hurt 对主角：规则已支持，主角血量大于 1 后才会用到。

## 未来要做（状态相关）

按建议顺序排列，每一步都只改状态和状态接口，具体玩法（敌人行为、关卡、存档内容）等设计确定后再接入。

1. 返回主菜单时重置关卡：Scene 增加 `resetLevel()` 接口，LevelState 允许 InProgress → Preparing；`returnToMainMenu()` 在确认后调用它，再次进入训练从头开始。
2. 读档的状态接口：Scene 增加 `loadFromSave()`，走 InGame → Loading → InGame；死亡页面的"继续"改为调用它（没有存档时仍然回出生点重开）。存档内容的读取（SaveGameStore::load）本身不在状态范围内。
3. LevelState 胜利 → 结算页：加上 UIPage::Results 的页面骨架（先只有"返回主菜单 / 重开"），Victory 时打开；胜利条件本身等关卡设计。
4. 暂停来源分开：PauseReason::WindowFocusLost（失焦自动暂停、回来自动继续，不弹菜单）和 SystemDialog（手柄断开）接上 request / release，暂停菜单只负责 PauseMenu 来源。
5. Preparing 阶段计时：`LevelState::Preparing` 期间加开场倒计时的接口（时长 0 = 立刻开始），不改转换规则。
6. 语言变化通知：给 `Localization` 加"语言变化"监听，以后有缓存文字的系统（对话框、提前排版的长文本）时再用。
7. 等玩法设计后再做：EnemyAIState、AttackPhase（攻击前后摇）、主角 Hurt、GameplayMode、SkillState、ShadowState、TrapState、StatusEffect、SceneTransition、BossPhase、SaveState、Respawning。

## 状态设计

### AppState（应用状态：整个程序当前所处的阶段）【引擎层 PR，MainMenu 随主菜单接入】

- Booting（初始化窗口、引擎和基础系统）
- MainMenu（主菜单）
- Loading（加载存档、关卡或切换场景）
- InGame（已进入游戏，包含游玩、剧情和结算）
- Exiting（释放资源并退出）

### LevelState（关卡状态：当前关卡的进度与结果）【引擎层 PR】

- Preparing（场景已加载，正在准备开局、布置角色或倒计时）
- InProgress（关卡正式进行中）
- Victory（已达成胜利条件）
- Defeat（已达成失败条件）

### GameplayMode（游玩模式：当前的交互方式，加入对话和演出功能时引入）【以后】

- Normal（正常控制角色）
- Dialogue（进行对话选择和推进）
- Cutscene（播放剧情演出，由脚本控制）

### PauseState（暂停状态：独立于应用、关卡和游玩模式，由 PauseController 根据 PauseReason 集合计算）【引擎层 PR】

- Running（未暂停，按当前阶段和模式更新游戏）
- Paused（暂停世界模拟，保留当前阶段和模式，继续处理菜单和绘制）

### PauseReason（暂停来源：后期按来源独立管理，所有暂停请求解除后才继续游戏）【引擎层 PR，先只实现 PauseMenu】

- PauseMenu（玩家打开暂停菜单）
- WindowFocusLost（窗口失去焦点时请求暂停；目前失焦直接弹出暂停菜单，即按 PauseMenu 处理）
- SystemDialog（控制器断开等系统提示请求暂停）

### UIPage（界面页面：由 GameEngine 的 UIPageStack 管理，并保留返回原页面的关系，`engine/ui_page.h`）【UIPage】

- None（没有页面：正在游玩，页面栈为空）
- MainMenu（主菜单页面，AppState::MainMenu 时显示）
- PauseMenu（暂停菜单页面：在栈里时请求 PauseReason::PauseMenu）
- Settings（设置页面，可从主菜单或暂停菜单进入，返回原页面）
- Results（显示关卡结果的结算页面）【以后，目前只有枚举】
- Defeat（死亡页面：主角死亡演出结束后弹出，替换其他所有页面，不能用 Esc 关闭）
- Confirm（通用"是 / 否"确认页：叠在 PauseMenu 或 Defeat 上，Esc = 否；要确认的动作由 GameEngine 记下）

规则：

- 根页面（MainMenu、PauseMenu、Results、Defeat）用 `open()` 打开，替换整个栈。
- 子页面用 `push()` 叠在当前页面上：Settings 只能叠在 MainMenu 或 PauseMenu 上，Confirm 只能叠在 PauseMenu 或 Defeat 上。子页面上不能再叠子页面。
- `back()` 回到上一页；Esc 只对 PauseMenu（关闭并继续游戏）、Settings（返回上一页）和 Confirm（选"否"，返回上一页）有效。
- 最上层页面变化时通知监听者（UIPageChangedEvent）。
- 只有 AppState 为 InGame、没有暂停、页面栈为空时场景才推进。

### LifeState（实体生命状态：由各实体自己管理，`entities/life_state.h`）【实体 PR】

- Alive（存活）
- Dying（死亡演出中：主角 1 秒，敌人 0.5 秒（暂定）。不能行动、不能被选为目标，再受伤无效）
- Dead（死亡演出结束。主角进入 Dead 时关卡失败，弹出死亡页面：继续（暂时回出生点重开）/ 保存并退出）
- Respawning（正在复活，有复活流程时再加入）【以后】

转换：Alive → Dying → Dead → Alive（只有 Dead 之后才能复活）。

### MovementState（实体移动状态：可与动作状态同时存在，`entities/movement_state.h`）【实体 PR】

- Grounded（位于地面）
- Rising（在空中上升）
- Falling（在空中下落，竖直速度为 0 时也算下落）

由物理更新每帧推导，不用 StateMachine，没有转换规则和事件。

### ActionState（实体动作状态：描述角色当前执行的动作，`entities/action_state.h`）【实体 PR】

- None（未执行特殊动作）
- Attacking（正在攻击，近战或远程，持续 0.15 秒（暂定，以后可能随攻速变化））
- Blocking（正在格挡）
- Dodging（正在闪避，0.2 秒，期间无敌）
- Hurt（受击硬直：敌人 0.3 秒，期间无敌、不能做任何操作。主角目前只有 1 滴血，不会进入）

所有动作的计时都在角色自己身上。转换规则：

| 当前 \ 目标 | None | Attacking | Blocking | Dodging | Hurt |
|---|---|---|---|---|---|
| None | – | ✓ | ✓ | ✓ | ✓ |
| Attacking | ✓ | 重新计时 | ✗ | ✓ | ✓ |
| Blocking | ✓ | ✗ | – | ✓ | ✓ |
| Dodging | ✓ | ✗ | ✗ | – | ✗ |
| Hurt | ✓ | ✗ | ✗ | ✗ | – |

主角操作规则：

- 按住攻击键（近战或远程）会一直攻击，冷却一好就自动出下一次。
- 闪避必须重新按下才触发；一直按住闪避键，冷却好了也不会自动闪避。
- 防御中按下闪避会立刻闪避；闪避中按住防御，闪避结束后直接进入防御。
- 一直按住防御键，防御冷却一好就自动进入防御，不需要重新按下。
- 以后加入攻击前后摇时重新整理这套流程。

### AttackPhase（攻击阶段：Attacking 内部的细分，加入攻击动作和前后摇时引入）【以后】

- Windup（前摇：已经出手，还没产生判定）
- Active（判定中：刀光或子弹在这段时间生效）
- Recovery（后摇：判定结束，动作还没收回）

加入后要重新整理攻击、闪避、防御之间的打断规则。

### SkillState（技能状态：每个技能各有一份，例如符文定神、开立场、回血）【以后】

- Ready（可以释放）
- Casting（正在施法，可能被打断）
- Active（效果持续中，例如立场存在期间）
- Cooldown（冷却中）

### ShadowState（影子状态：由 ShadowManager 管理，目前用计时和空指针表示）【以后】

- Recording（正在记录主角的移动，还没生成影子）
- Active（影子存在，10 秒后消失）
- Expired（影子已消失，等待重新开始记录）

### TrapState（陷阱状态：由各个陷阱自己管理，做埋伏陷阱时引入）【以后】

- Armed（已布置，等待触发）
- Triggered（被触发，正在生效）
- Spent（已失效，等待移除）

### EnemyAIState（敌人行为状态：由敌人 AI 管理，与 ActionState 同时存在）【以后，敌人行为确定后再做】

- Idle（待机）
- Patrol（在巡逻范围内来回移动）
- Chase（玩家进入侦测范围后追击）
- Attack（玩家进入攻击范围后发动攻击）
- Return（丢失目标后回到巡逻点）

### StatusEffect（实体状态效果：按规则叠加，不作为单个互斥状态保存）【以后】

Invulnerable 已随实体 PR 实现为查询 `Character::isInvulnerable()`（Dodging 或 Hurt 时为 true），还不是可叠加的状态效果。

- Stunned（眩晕，暂时无法行动）
- Slowed（减速）
- Invulnerable（无敌，暂时免疫伤害）
- Shielded（立场护盾：开立场后获得，与 Invulnerable 区分，例如只挡远程攻击）【以后，做开立场时引入】

### SceneTransition（场景切换：在 AppState 为 Loading 期间使用，有第二个场景时引入）【以后】

- FadeOut（旧场景淡出）
- Loading（加载新场景资源）
- FadeIn（新场景淡入）

### BossPhase（Boss 阶段：由 Boss 实体管理，配合 GameEvent::BossStarted / BossDefeated）【以后】

- Phase1（第一阶段）
- Phase2（第二阶段，血量降到阈值后进入）
- Enraged（狂暴阶段）

### SaveState（存档状态：存档变慢或改为自动存档时引入）【以后】

- Idle（未在存档）
- Saving（正在写入存档）
- Succeeded（存档成功）
- Failed（存档失败）
