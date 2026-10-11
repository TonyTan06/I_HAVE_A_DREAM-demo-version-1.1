### AppState（应用状态：整个程序当前所处的阶段）

- Booting（初始化窗口、引擎和基础系统）
- MainMenu（主菜单）
- Loading（加载存档、关卡或切换场景）
- InGame（已进入游戏，包含游玩、剧情和结算）
- Exiting（释放资源并退出）

### LevelState（关卡状态：当前关卡的进度与结果）

- Preparing（场景已加载，正在准备开局、布置角色或倒计时）
- InProgress（关卡正式进行中）
- Victory（已达成胜利条件）
- Defeat（已达成失败条件）

### GameplayMode（游玩模式：当前的交互方式，加入对话和演出功能时引入）

- Normal（正常控制角色）
- Dialogue（进行对话选择和推进）
- Cutscene（播放剧情演出，由脚本控制）

### PauseState（暂停状态：独立于应用、关卡和游玩模式，当前可用布尔值表示）

- Running（未暂停，按当前阶段和模式更新游戏）
- Paused（暂停世界模拟，保留当前阶段和模式，继续处理菜单和绘制）

### PauseReason（暂停来源：后期按来源独立管理，所有暂停请求解除后才继续游戏）

- PauseMenu（玩家打开暂停菜单）
- WindowFocusLost（窗口失去焦点时请求暂停）
- SystemDialog（控制器断开等系统提示请求暂停）

### UIPage（界面页面：由界面管理，并保留返回原页面的关系）

- MainMenu（主菜单页面）
- PauseMenu（暂停菜单页面）
- Settings（设置页面，可从主菜单或暂停菜单进入）
- Results（显示关卡结果的结算页面）

### LifeState（实体生命状态：由各实体及其系统管理）

- Alive（存活）
- Dead（死亡）
- Respawning（正在复活，有复活流程时再加入）

### MovementState（实体移动状态：可与动作状态同时存在）

- Grounded（位于地面）
- Rising（在空中上升）
- Falling（在空中下落）

### ActionState（实体动作状态：描述角色当前执行的动作）

- None（未执行特殊动作）
- Attacking（正在攻击）
- Blocking（正在格挡）
- Dodging（正在闪避）

### StatusEffect（实体状态效果：按规则叠加，不作为单个互斥状态保存）

- Stunned（眩晕，暂时无法行动）
- Slowed（减速）
- Invulnerable（无敌，暂时免疫伤害）
