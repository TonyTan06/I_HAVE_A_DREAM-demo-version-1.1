# 游戏状态设计

每节标题后的标记表示计划在哪一步实现：

- 【引擎层 PR】：已实现（StateMachine<T>、AppState、PauseController、LevelState）
- 【实体 PR】：已实现（MovementState、LifeState、ActionState，以及受击无敌）
- 【以后】：等对应功能出现时再实现

### AppState（应用状态：整个程序当前所处的阶段）【引擎层 PR】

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

### UIPage（界面页面：由界面管理，并保留返回原页面的关系）【以后】

- MainMenu（主菜单页面）
- PauseMenu（暂停菜单页面）
- Settings（设置页面，可从主菜单或暂停菜单进入）
- Results（显示关卡结果的结算页面）
- Defeat（死亡页面：主角死亡演出结束后弹出，不能用 Esc 关闭。已实现为 `engine/defeat_menu.h`，目前由 GameEngine 直接管理，引入 UIPage 后再并入）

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
