# 游戏状态设计

每节标题后的标记表示计划在哪一步实现：

- 【引擎层 PR】：当前 state 改造（StateMachine<T>、AppState、PauseController、LevelState）
- 【实体 PR】：引擎层合并后，实体状态改造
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

### LifeState（实体生命状态：由各实体及其系统管理）【实体 PR】

- Alive（存活）
- Dying（死亡演出中，动画播完后再进入 Dead 或复活）
- Dead（死亡）
- Respawning（正在复活，有复活流程时再加入）

### MovementState（实体移动状态：可与动作状态同时存在）【实体 PR】

- Grounded（位于地面）
- Rising（在空中上升）
- Falling（在空中下落）

### ActionState（实体动作状态：描述角色当前执行的动作）【实体 PR】

- None（未执行特殊动作）
- Attacking（正在攻击）
- Blocking（正在格挡）
- Dodging（正在闪避）
- Hurt（受击硬直，短时间无法行动，通常配合短暂无敌）

### EnemyAIState（敌人行为状态：由敌人 AI 管理，与 ActionState 同时存在）【实体 PR】

- Idle（待机）
- Patrol（在巡逻范围内来回移动）
- Chase（玩家进入侦测范围后追击）
- Attack（玩家进入攻击范围后发动攻击）
- Return（丢失目标后回到巡逻点）

### StatusEffect（实体状态效果：按规则叠加，不作为单个互斥状态保存）【以后，Invulnerable 随实体 PR 的受击硬直一起做】

- Stunned（眩晕，暂时无法行动）
- Slowed（减速）
- Invulnerable（无敌，暂时免疫伤害）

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
