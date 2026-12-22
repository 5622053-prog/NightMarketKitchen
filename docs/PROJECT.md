# 夜市厨房项目说明

## 游戏规则

玩家一次只拿一件物品。两张原创 3D 厨房地图使用同一套移动、加工、装盘与交单规则。每局 240 秒，目标 8 分。订单独立倒计时，同菜有多单时匹配创建最早且仍有效的一张。生食、焦食、错菜和超时单均不能获得分数。选关、暂停、继续、重开和结算都由游戏内界面操作。

- 街口炒饭摊有煎蛋、炒饭、蛋炒饭、牛肉炒饭、牛肉蛋炒饭。两口炒锅在后排，牛肉需先切配。
- 巷尾炭烤摊有烤青椒、烤香菇、青椒牛肉拼盘、香菇牛肉拼盘。两处烤位位于中岛，青椒直接烤，香菇和牛肉先切。拼盘在同一烤位完成。
- 两关都只有四只盘。普通桌和专用装盘台均可装盘。拿空净盘也能直接从锅或桌取一份菜。焦食可以装进盘里，垃圾桶倒掉后仍须洗原盘。

## 主要对象和交互

| 对象 | 职责 | 和谁配合 |
| --- | --- | --- |
| `KitchenLayout` | 按关卡给出地图、工位、出生点和站立范围 | `GameScene` 读取同一份地图生成画面和判断碰撞 |
| `GameScene` 与 HUD | 接受按键，识别面向的工位，管理手持物与显示 | 把加工、装盘、交单交给对应模块 |
| `RoundState` | 管理本局时钟、暂停和结束 | `GameScene::update()` 只在营业状态推进各系统 |
| `CuttingBoard`、`FryingPan` | 保存食材和切配、火候进度，每个加热位独立 | `FoodRules` 提供加工参数，`GameScene` 用 E、F 触发交互 |
| `RecipeBook`、`PlateSystem` | 匹配配方、保存盘号和盘中菜、回收洗盘 | 菜装进原盘后，场景清除源位置的食材 |
| `OrderBook` | 管理有效订单、交付匹配和总分 | 从 `PlateSystem` 查菜，从 `ScoreRules` 查分值 |

一次正常交单依次经过取料、加工、装盘和出餐。玩家朝目标按 E 时，`GameScene` 找到工位并调用对应对象。装盘成功后才清掉锅、桌面或手里的原食物。出餐时 `OrderBook` 先核对盘子和订单，再移除命中的单并计分。失败时保留原物，给出提示。

餐盘的一般状态顺序为 **净空盘 → 已装菜 → 等待回收 → 脏盘 → 洗盘中 → 净空盘**。倒菜时已装菜直接变为脏盘。暂停时局时、订单、加热、回收和洗盘一起停止。切关或重开时清零相关状态。

## 结构、状态与时序图

### 对象组合关系

```mermaid
flowchart TB
    subgraph A["A：场景与集成"]
        Scene["GameScene : public cocos2d::Scene"]
        Round["RoundState<br/>局时 / 暂停 / 结算"]
        Layout["KitchenLayout<br/>MapFor / BuildStations / CanStandAt / FindTargetStation"]
        Input["输入与交互分派（方法组）<br/>WASD / E / F / P / R / M<br/>handleInteract / interactPending_"]
        Motion["移动、碰撞与工位目标（字段/方法）<br/>playerX_ / playerZ_ / faceX_ / faceZ_<br/>stations_ / selectedStationIndex_<br/>CanStandAt / FindTargetStation"]
        View["场景节点与显示（方法组）<br/>worldCamera_ / chef_ / 灯光<br/>refreshVisuals / refreshProgressBars"]
        Flow["流程与盘位置（方法组/字段）<br/>inHome_ / inSettings_ / inLevelMenu_<br/>startLevel / resetScene / 暂停 / 结算<br/>plateLocations_ / tablePlateIds_ / returnQueue_"]
    end
    subgraph B["B：食材与加工"]
        Board["CuttingBoard"]
        Woks["std::array&lt;WokStation, 2&gt;<br/>WokStation = FryingPan"]
        Ingredient["RiceBin / EggCrate / BeefBox"]
        Surface["vector 存放 6 张 EmptyTable / PlatingStation / TrashBin"]
        FoodRules["FoodRules<br/>加工、火候与可取规则"]
        Types["FoodTypes<br/>FoodPiece / Item / FoodTag / DishId"]
        Slot["FoodSlot<br/>单槽位：切配/锅内食材"]
    end
    subgraph C["C：配方、餐盘与订单"]
        Recipe["RecipeBook<br/>MatchRecipe / CheckRecipe"]
        Plates["PlateSystem<br/>4 只盘 / 五态 / 回收与洗盘"]
        PlateN["Plate[4]<br/>状态 + 盘内 0～2 件"]
        Orders["OrderBook<br/>有效单 / 倒计时 / 匹配"]
        OrderN["Order（最多 2 张）<br/>目标菜号 / points / remaining"]
        Scores["ScoreRules<br/>两关九菜分值"]
        SelfCheck["规则自检（验证模块）<br/>RecipeSelfCheck / OrderSelfCheck / PlateSelfCheck"]
    end
    Scene --> Round
    Scene --> Board
    Scene --> Woks
    Scene --> Ingredient
    Scene --> Surface
    Scene --> Plates
    Scene --> Orders
    Scene --> Input
    Scene --> Motion
    Scene --> View
    Scene --> Flow
    Scene -.-> Layout
    Scene -.-> FoodRules
    Scene -.-> Recipe
    Board -.-> Types
    Board --> Slot
    Woks -.-> Types
    Woks --> Slot
    FoodRules -.-> Types
    Recipe -.-> Types
    Plates --> PlateN
    Plates -.-> Types
    Orders --> OrderN
    Orders -.->|tryServe 校验与消耗| Plates
    Orders -.->|addOrder 时取分值| Scores
    Orders -.-> Types
    Scores -.-> Types
    Flow -.->|记录 plateId 的位置| Plates
    SelfCheck -.-> Recipe
    SelfCheck -.-> Plates
    SelfCheck -.-> Orders
```

实线表示对象持有或组合，虚线表示调用、查询或依赖规则函数；`HUD` 和 Cocos 节点属于 `GameScene` 的显示层，不另造业务状态。`GameScene` 持有各对象，`KitchenLayout`、`FoodRules`、`FoodTypes` 和 `RecipeBook` 提供规则或类型查询，`OrderBook` 先向 `PlateSystem` 查询盘状态，匹配后调用其 `tryServe` 使餐盘进入待回收状态，分数只保存在订单簿一处。`PlateSystem` 内部固定管理 4 只 `Plate`；`OrderBook` 保存当前最多 2 张订单。

A 子图中的“输入与交互分派”“移动、碰撞与工位目标”“场景节点与显示”“流程与盘位置”是 `GameScene` 的方法组或字段，不是独立业务对象；它们表示 A 负责的输入、移动、碰撞、工位选择、场景显示、流程切换和盘位置记录。主页/设置/选关/HUD 的界面实现由 C 参与，B 参与加工进度显示，A 负责把它们接进场景流程。

青椒箱和香菇箱是工位类型，GameScene::takeIngredient 通过 MakePiece 构造食材。

图中归属：A 负责场景、角色、碰撞、工位选择、局时和显示层；B 负责食材、切配、加热、加工反馈和加工模型；C 负责配方、盘循环、订单匹配和计分。

### 餐盘五态循环

```mermaid
stateDiagram-v2
    [*] --> Free
    Free --> Loaded: 九道菜均按一份成品装盘
    Loaded --> AwaitingReturn: 交单成功（OrderBook 消单并加分）
    Loaded --> Dirty: 倒菜 / 清理焦食
    AwaitingReturn --> Dirty: 回收计时到（默认 3 秒）
    Dirty --> Washing: 放入空水槽
    Washing --> Free: 洗满时长后取走
    note right of Free : 可位于盘架、手中、桌面或装盘台；位置由 A 的盘位表记录
    note right of AwaitingReturn : 交单后待回收；update(dt) 计时
    note left of Dirty : 只能取到水槽；空水槽判定在 PlateSystem
    note left of Washing : 按住 F 推进；松开保留实际进度
    note right of Loaded : 失败不改变状态；<br/>生食、焦食、错菜、空盘均不交单；<br/>失败的装盘保留原食材
```

四只固定的盘在 `Free`、`Loaded`、`AwaitingReturn`、`Dirty`、`Washing` 之间转移；总数守恒，水槽同一时刻最多一只盘。失败操作不改变状态：例如脏盘不能直接装菜、未洗净不能取走、焦食和错菜不能交单。暂停时回收计时和洗盘进度一起停止，重开时所有盘回到净空盘。

### 端盘、装菜、交单时序

```mermaid
sequenceDiagram
    actor Player
    participant GameScene
    participant KitchenLayout
    participant FryingPan
    participant PlatingStation
    participant RecipeBook
    participant PlateSystem
    participant OrderBook

    Note over GameScene,OrderBook: 每帧同一 stepDt：先推进局时和订单并移除超时单，再消费 E；暂停时整段不执行
    Note over OrderBook: 订单 points 在下单 addOrder 时由 ScoreRules 写入，交单只使用已存值
    Player->>GameScene: 按 E 设置 interactPending_
    GameScene->>KitchenLayout: handleInteract 中按当前位置和朝向重新选工位
    GameScene->>FryingPan: 持净盘面对锅，Peek 读取食材
    GameScene->>PlateSystem: 检查盘号有效且状态为 Free
    alt 焦食
        GameScene->>PlateSystem: tryPlate 写入焦食标签，供清理
    else 普通食材
        GameScene->>RecipeBook: CheckRecipe 核对食材与加工状态
        opt 匹配成功
            GameScene->>PlatingStation: PlateDishOnPlate 传入食材副本
            PlatingStation->>PlateSystem: tryPlate 写入成品标签
        end
    end
    alt 装盘成功
        GameScene->>FryingPan: Clear 清空这一口锅
    else 装盘失败
        GameScene-->>Player: 保留原物并显示原因
    end

    Player->>GameScene: 出餐口按 E
    GameScene->>OrderBook: tryServe(plateId, plateSystem)
    OrderBook->>PlateSystem: isValidId / state / itemCount / item
    alt 有有效订单且熟菜号匹配
        OrderBook->>PlateSystem: tryServe(plateId)
        PlateSystem-->>OrderBook: AwaitingReturn
        OrderBook->>OrderBook: 取最早有效同菜单的 points，移除该单并累计分数
        OrderBook-->>GameScene: Ok
        GameScene->>GameScene: 清手、同步盘位并增加完成单数
    else 无单、生食、焦食、错菜或过期
        OrderBook-->>GameScene: 返回具体失败原因
        Note over PlateSystem: 保留盘内菜和盘状态，不吞盘
    end
    Note over GameScene,KitchenLayout: 移动后再次选目标，用于持续操作和选中框
    GameScene->>KitchenLayout: FindTargetStation(stations_, playerX_, playerZ_, faceX_, faceZ_)
    KitchenLayout-->>GameScene: 目标工位下标或 -1
```

每帧 `GameScene::update` 的实际顺序：

1. 主页、设置、选关、暂停和结算状态直接返回，不推进任何模块；
2. 将 `min(dt, 0.05f)` 传入 `RoundState::advance`，以返回的本局有效时长作为 `stepDt`，再用同一 `stepDt` 推进 `OrderBook` 并移除超时单；
3. 如果本帧局时归零，停止输入并刷新 HUD，不再处理 E；
4. 营业中先消费 E 的 `interactPending_`，避免同一帧先交单后被超时单重复处理；
5. 处理补单计时、移动与分轴碰撞、目标工位选择、砧板/加热位/盘子推进，最后刷新 HUD 和进度条。

## 用到的 C++ 特性

| 特性 | 在哪里用 | 解决什么问题 |
| --- | --- | --- |
| 继承与多态 | `GameScene : public cocos2d::Scene`，重写 `init()` 和 `update(float dt)` | 引擎通过统一的场景接口调用游戏自己的初始化与每帧逻辑 |
| 封装与对象组合 | `GameScene` 持有 `RoundState`、烤位、订单簿和盘子系统 | 各对象维护自己的状态。场景调用接口即可，避免在 HUD 或输入层重复写加工与计分规则 |
| STL 容器 | `std::array` 管两个加热位和两个订单位置，`std::deque` 管待取脏盘，`std::vector` 保存实际工位和订单 | 固定数量用数组，按回收顺序取盘用队列，可变条数用向量 |
| 运算符重载 | `FoodPiece`、`Item` 的 `operator==`，见 `FoodTypes.h` | 自检可直接比较操作前后的食材，验证失败时类型、切配和累计火候均保留 |
| 函数重载 | `FryingPan.h` 20～23 行 `CookProgress()` / `CookProgress(int index)`；`FoodRules.h` 的 `IsReadyToPlate(const FoodPiece&)` / `IsReadyToPlate(const Item&)`；`PlateSystem.h` 125～126 行 `update(float, bool)` / `update(float)` | 同一操作按食材形态或调用参数选择实现，默认参数和旧调用保持兼容 |
| 枚举类 | `CookState`、`DishId`、`PlateState`、`PlateResult`、`OrderResult`、`RoundStatus` 等均为 `enum class` | 状态和结果有明确作用域，避免整数误传和隐式转换 |
| Lambda | `GameScene.cpp` 的 `std::any_of` 判断焦料；`GameHud.cpp` 的 `makeProgressLabel`、`drawProgressTag`；`OrderBook.cpp` 的过期单过滤 | 就地表达一次性的查找、绘制和清理条件，不增加全局函数 |
| 类型转换 | `Classes/` 下 0 处 C 风格强制转换；全用 `static_cast` / `dynamic_cast`，例如 `FoodTypes.h` 的枚举/数值转换和 `GameScene.cpp` 对 `GLViewImpl` 的 `dynamic_cast` | 明确转换边界，减少旧式强制转换带来的隐式风险 |

## 加分项与核查方法

| 加分方向 | 本项目实现内容 | 演示与核查方式 |
| --- | --- | --- |
| 功能扩展 | 4 只固定盘的回收、洗盘闭合；普通桌装盘；持净盘从锅或桌直接取菜；焦食装盘，倒进垃圾桶后保留脏盘并继续循环 | 游戏中连续用完 4 只盘，演示焦食拒收、倒菜、洗净和同一只盘再用 |
| 代码质量 | 8 套启动自检与 4 套独立命令行测试（cooking 复用 fried_egg）；失败操作保留原食材；`Classes/` 下 0 处 C 风格强制转换 | 分别运行 scripts 下的 selftest_food、selftest_pickup、selftest_fried_egg、selftest_stage4 脚本 查看 `SELFCHECK PASS` 和 `GameScene::init` 日志 |
| 协作工程 | 86+ 次三人分支提交与 PR 整合；可复现构建脚本与带自动解压验证的打包脚本 | 查看分支和 PR 历史，运行 `build.ps1`、`package-release.ps1` |
| 体验平台 | 两张原创 3D 主题摊位，108 组多料中间态模型；3D 投影连续进度条；主页缩放和 F11 全屏；双烤位同时加热、走远仍看进度；主菜单鼠标/键盘 | 在主页缩放、按 F11；双工位同时加热后走远查看火候和底部提示 |

## 现场演示分工

1. **A 场景。** 进入选关页，按 2 再按 Enter，从出生点走到两个烤位。指出选中框与底栏指向的工位，并用 `MapFor`、`FindTargetStation`、`CanStandAt` 解释布局、目标选择和碰撞。
2. **B 加工。** 演示青椒直接烤、香菇先切或双烤位独立计时。用净盘试取生食，再试熟食，说明什么时候清空源工位。
3. **C 订单和餐盘。** 演示正确交单与焦食拒绝交单，随后倒菜、洗盘并拿回空净盘。说明同菜多单的匹配顺序。

## 贡献与来源

角色分工为 A 场景和集成、B 食材与加工、C 配方订单与盘子。个人贡献以实际提交为准。第五阶段整合见 [PR #15](https://github.com/5622053-prog/NightMarketKitchen/pull/15)。B 的阶段五独立烤位实现见 [PR #17](https://github.com/5622053-prog/NightMarketKitchen/pull/17)，候选以主线现有实现为基础。C 的 [PR #16](https://github.com/5622053-prog/NightMarketKitchen/pull/16) 有 10 项独立配方检查已择取进入主线。阶段 7 贡献：B 的 `stage7/b-art` 负责场景、模型与美术资源，C 的 `stage7/c-ui-flow` 负责主页、HUD、节奏与鼠标交互。阶段 8 贡献：B 的 `stage8/b-progress` 负责双工位连续进度、加工反馈和九菜实测，C 的 `stage8/c-release` 负责订单边界测试、发布包脚本和说明文档。Git 历史中 刘琦 `<25528883@tongji.edu.cn>` 与 Chris-3-CHN `<2552883@tongji.edu.cn>` 均对应成员 C 刘琦（真实 7 位学号 2552883）。早期代码贡献可通过各模块 Git 历史查阅。

资源来源和授权见 [THIRD_PARTY.txt](THIRD_PARTY.txt)。AI 采用范围和相关记录见 [A_SCENE_AI.txt](ai/A_SCENE_AI.txt)、[AI_USAGE.txt](ai/AI_USAGE.txt) 和 [对话归档](ai/conversations)。个人实际试玩与个人未入库的 AI 对话由成员分别核对。
