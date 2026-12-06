# AI 对话记录：C1 盘子数量和状态规则

- 成员：刘琦（C）
- 日期：2026-12-03
- 任务：C 第一项任务「盘子数量和状态规则」（分支 `feat/c-plate-cycle`）
- 工具：DSH（DeepSeek Harness）会话，工作目录 `C:\Users\liuqi\Desktop\夜市炒饭摊项目`
- 说明：本文件按轮次整理本次任务的完整过程（每轮请求、关键判断、结论）。
  逐字原文可在 DSH 会话界面导出；若老师要求逐字版，导出后与本文件一并归档。

---

## 第 1 轮｜先读三份文档，明确角色

**请求**：附《夜市炒饭摊_每次写代码的操作流程》《夜市炒饭摊_三人开发操作手册》
《夜市炒饭摊_小组协作操作指南》三个 PDF，"先读这些文件和要求，注意其中命名规范，
完全按照他的要求来，还有我的角色是 c"。

**处理**：逐页读完 13 + 14 + 24 页；核对仓库 `C:\Dev\NightMarketKitchen`：
分支 `feat/c-plate-cycle`（与 origin 一致、无提交）、根 `Classes/` 尚未建立、
`Classes/GameTypes.h` 与 `docs/INTERFACES.txt` 不存在、`CMakeLists.txt` 的
`GAME_SOURCE`/`GAME_HEADER` 仍指向 `third_party/cocos-template/Classes`。

**结论**：C 的文件位置是 `Classes/Orders/`、`Classes/Plates/`、`Classes/UI/`；
检查记录放 `docs/checks/`；AI 记录放 `docs/ai/`。

## 第 2 轮｜写权限与文件边界

**请求**：本会话工作区是桌面目录，不允许直接动 `C:\Dev\NightMarketKitchen`；
共享类型等 A 定稿。

**处理**：实测确认越界写入被拒、`git fetch` 报
`cannot open '.git/FETCH_HEAD': Permission denied`；据此判定只能做"镜像目录交付"。
同时提醒 `third_party/cocos-template/Classes/Plates/` 两个空文件位置不合规。

## 第 3 轮｜补充第 10 页「合作接口：谁保存，谁修改」

**请求**：附图强调第 10 页"我总怕你没注意到"。

**处理**：按该页修正设计四点：
1. 撤销"已结算盘集合"——同一盘离开 `Loaded` 后无法再交单，不另造业务数据；
2. 不保存"手里/台面"位置字段——位置由 A 的手持编号表达，状态已隐含位置；
3. 计时只用 A 传入的 dt，禁止自起 `chrono`，暂停即冻结；
4. 方法名改用推荐的 `tryPlate` / `tryServe` / `update(dt)` / `reset`。

## 第 4 轮｜重申页面步骤

**请求**：把之前整理的"02 开始一项新任务"对照表贴回来，问是否还记得。

**处理**：确认记得，并补一条：分支已存在，按第 4 页不再执行 `git switch -c`。

## 第 5 轮｜先不做

**请求**："先不用做，你先读好规则就行"。

**处理**：停止编码，输出三份文档的规则摘要供核对。

## 第 6 轮｜参照 B 的成果，开始写盘子

**请求**：转述 B 第一部分完成内容（`FoodTypes.h`、`FoodItem.h`、`Rice/Egg/Beef`、
`FoodSlot`、`FoodSelfCheck`、CMake 登记、`SELFCHECK PASS` 约定），并说
"b的第一部分已经开始做了，我们也不等a了，我们也要写自己的盘子了"。

**处理**：
- 按同一套约定实现 `Classes/Plates/PlateSystem.h/.cpp` 与
  `PlateSelfCheck.h/.cpp`，命名空间 `nmk`，自检入口 `nmk::RunPlateSelfCheck()`；
- 用 MSVC 单独编译并运行自检；
- **首次运行 10 条失败**：`Plate::id` 从未赋值，导致"编号固定且连续"不变量全红、
  `findFreePlate` 取不到 0 号盘。修复：构造函数在 `resize()` 后按索引分配编号，
  `reset()` 不改编号；
- 复测：**55 项 PASS / 0 FAIL**，最后一行 `SELFCHECK PASS`，退出码 0，
  重新编译 0 error / 0 warning（MSVC 19.51.36260.0，x86，`/std:c++14 /W4 /utf-8`）。

**AI 给过但被否决的方案**：用一张"已结算盘号集合"防重复计分。
否决理由：状态机已经保证一次只结算一次，额外建表违反第 10 页
"记录里保存编号，画面不另造一份业务数据"。

## 第 7 轮｜定死 4 只盘子

**请求**："我们就规定四个盘子吧，说实话我没看懂文档对于盘子数量的说明。"

**处理**：
- 解释文档：第 3 页原话是"最终先设 4 只盘子，原型先用 2 只……这些是本组初始建议值，
  不是老师规定"。2 只是**最小原型**（用最少盘子先跑通回收洗盘流程），4 只是最终一局的数量，
  两者不是需要切换的开关。第 12 页"初始 N=4，原型 N=2"是同一意思。
- 改代码：新增 `kPlateCount = 4` 作为唯一配置并设成构造函数默认值；
  `kPrototypePlateCount = 2` 降级为"仅验证数量可配"的测试值；
  构造时传 0 改为退回 4 只而不是 2 只。
- 重写自检：主流程改成 4 只盘走完整循环，另加"2 只也自洽"和"传 0 退回 4 只"两条；
  重编译后 **69 项 PASS / 0 FAIL**，`SELFCHECK PASS`，0 warning。
- 检查记录、AI 登记、交付说明里的数字与"4 只"口径同步更新。

---

## 本次任务的最终交付清单

| 文件 | 说明 |
|---|---|
| `Classes/Plates/PlateSystem.h` | 盘子编号、五状态枚举、失败原因枚举、N 与时长常量、接口声明 |
| `Classes/Plates/PlateSystem.cpp` | 状态迁移、回收计时、洗盘进度、总数守恒与不变量校验 |
| `Classes/Plates/PlateSelfCheck.h` | 自检入口声明 |
| `Classes/Plates/PlateSelfCheck.cpp` | 69 项自检（4 只盘主流程 + 2 只参数验证 + 传 0 退化保护） |
| `CMakeLists.txt` | 追加 2 个 .cpp / 2 个 .h 登记 |
| `docs/checks/C-plate-cycle.md` | 检查记录（含首次失败与修复） |
| `docs/ai/AI_USAGE.txt` | AI 采用范围登记 |

## 尚未验证 / 交给下一轮

- 游戏内表现：等 A 的 `GameScene` 接入，届时在 `init()` 加一行
  `nmk::RunPlateSelfCheck();` 即可看到结果；
- `SinkStation` 的 `interact`：等 B 起草的统一工位接口；
- 订单匹配与计分：`OrderSystem`（下一轮）；
- 界面显示盘数与洗盘进度：`Classes/UI`。
