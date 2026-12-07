# C-plate-cycle 检查记录（阶段 1 复核版）

- 负责人：刘琦（C）
- 任务：阶段 1「共同起点」中 C 的部分——实际运行固定盘数、回收、洗盘、重置检查，并把自检调用方法写给 A
- 分支：`feat/c-plate-cycle`
- 提交号：待填（`git log --oneline -1` 前 7 位）
- 改动文件：`Classes/Plates/PlateSystem.h`、`PlateSystem.cpp`、`PlateSelfCheck.h`、`PlateSelfCheck.cpp`（`CMakeLists.txt` **未改动**，4 个文件首次 PR 已登记）
- 检查日期：2026-12-06
- 依据（现行）：
  - `最终要求/夜市游戏_六阶段小组协作任务单.pdf` 阶段 1、阶段 3、阶段 5
  - `最终要求/双地图设计与三人分工(1).pdf` 第 2 页、第 6 页
  - 旧版《小组协作操作指南》《三人开发操作手册》《每次写代码的操作流程》的页码引用**已作废**

## 盘子数量的规定

- **默认 4 只**（`nmk::kPlateCount = 4`），是构造函数默认值，不是写死的规则。
- 两份新文件只写「盘数由关卡配置」，没有规定具体数字。试玩起点建议：**第一关 4 只、第二关 5 只**。
  - 4 只的理由：两口锅并行 + 最多两只盘在途，再少会卡成「站着等洗盘」，再多（6 只）几乎永远不缺盘，
    「盘子用尽 → 洗干净再用」这条循环就演不出来，而阶段 3、阶段 6 都要求能现场演示它。
  - 第二关多 1 只：双拼要「一件先放盘上，等第二件烤好再补」，那只半盘在等待时不能给别人用。
- 数量与时长都是构造参数（`PlateSystem(count, returnDelay, washDuration)`），关卡配置改数字即可，不动类结构。
- 2 只只作为「数量确实可配」的验证（第 10 组），不是上线配置；传 0 会退回 4 只（第 11 组）。

## 检查环境

| 项 | 值 |
|---|---|
| 编译器 | MSVC 19.51.36260（Visual Studio 18 Community，x86 目标） |
| 编译参数 | 两种都试过：① `/nologo /EHsc /std:c++14 /W4 /utf-8`；② 与仓库一致、**不加 `/utf-8`** 的 `/nologo /EHsc /std:c++14 /W3`（默认 936 代码页） |
| 源文件编码 | **UTF-8 with BOM**（MSVC 在 936 代码页下必须；无 BOM 会报 C4819，甚至把中文注释误读成 GBK 而吞掉下一行） |
| 编译结果 | 两种参数均 0 error、**0 warning** |
| 运行方式 | 纯逻辑模块，用独立 main 调用 `nmk::RunPlateSelfCheck()`；尚未接入游戏 |
| 自检结果 | **170 项 PASS / 0 FAIL**，`[summary] 170 checks, 0 failed`，末行 `SELFCHECK PASS`，退出码 0（两种编译参数下一致） |
| 临时验证目录 | 系统临时目录（ASCII 路径），源码与交付目录 4 个文件逐字节一致；未产生需提交的产物 |

> 本模块还没有调用方（A 的 `GameScene` 尚未接进来），所以本轮用「单独编译 + 自检」验证规则输入输出；
> **游戏内表现未验证**。仓库内 `build.ps1` 第一次运行失败于编码问题，修复记录见下一节。

## 本轮复核改了什么

| # | 改动 | 原因 |
|---|---|---|
| 1 | 头注释与自检依据全部换成两份最终文件，删除旧手册页码 | 旧要求已作废，检查记录不能继续引旧页码 |
| 2 | `PlateSystem` 增加 `returnDelaySec` / `washDurationSec` 两个构造参数与只读查询 | 回收、洗盘时长要能按关卡/试玩调整，不再写死 3 秒 |
| 3 | `tryBeginWash` 先判盘状态、再判水槽占用 | 拿着净空盘站在已占用水槽前，应提示「这只盘不用洗」，而不是「水槽有人」 |
| 4 | `tryFinishWash` 增加 `sinkPlate_ == id` 校验 | 只信状态不信水槽记录，不变量一旦被破坏会静默放行；现在一律拒绝 |
| 5 | 自检从 69 项扩到 170 项，18 组场景 | 补上「洗盘中暂停」「重开清掉正在洗的盘」「盘数/时长由关卡配置」「同一只盘两轮」「负 dt 与 NaN」「双拼逐件加入」 |
| 6 | 盘内容由「单个 FoodTag」改为「件列表」，新增 `tryAddItem` / `itemCount` / `item` | 双拼要求同一只盘放两件（B 在 PR 里指出：原接口第二次一定返回 `PlateNotFree`）；`tryPlate` 现在只放第一件，第二件走 `tryAddItem`，最多 2 件，状态始终 `Loaded` |
| 7 | 4 个源文件改存 **UTF-8 with BOM** | 仓库构建没加 `/utf-8`，无 BOM 时 MSVC 按 936 读，中文注释触发 C4819 并吞注释行，详见下一节 |

**对外接口保持兼容**：`tryPlate`、`tryServe`、`tryBeginWash`、`tryFinishWash`、`update`、`reset`、`findFreePlate`、
`countInState`、`countAll`、`checkInvariants`、`foodTag` 全部保留；新增 `tryAddItem`、`itemCount`、`item`。
`Plate` 内部由单个编号改成件列表，但 A/B 只调方法，不碰内部结构，现有写法不受影响。

## 仓库内构建：第一次失败与修复（2026-12-06）

**现象**：仓库里 `scripts/build.ps1` 编译 `PlateSelfCheck.cpp` 失败，报

```
warning C4819: 该文件包含不能在当前代码页(936)中表示的字符
PlateSelfCheck.cpp(36): error C2065: “step”: 未声明的标识符
PlateSelfCheck.cpp(37): error C2065: “plates”: 未声明的标识符
...（后面成片报错，最多 100 条后停止）
```

**原因**：文件存成了「UTF-8 无 BOM」。本机是一个中文字符由 3 个字节组成，被 MSVC 按 GBK（936）两个字节一组读，
行尾某些字节会被当成 GBK 的续字节，把换行或下一个字符吃掉——典型表现就是某行 `//` 注释把下一行吞了，
于是 `checkTotal` 的函数体失去声明上下文，`step`、`plates` 一起变成「未声明」。
这**不是逻辑错误**，逻辑版在 `/utf-8` 下一直是 170 项全过。

**修复**：4 个源文件改存 **UTF-8 with BOM**（`EF BB BF` 开头），MSVC 见到 BOM 就按 UTF-8 解析，不再受代码页影响。
没有改 CMakeLists、也没有要求全组加 `/utf-8` 开关，改动只在这 4 个文件内部。

**复验**：用与仓库相同的参数（`/W3`，不加 `/utf-8`，默认 936）重新编译，0 error / 0 warning，170 项 PASS；
再用 `/W4 /utf-8` 编译同样 0 warning，170 项 PASS。

**仓库内结果（2026-12-06 19:07）**：换成 BOM 版本后，本机 `scripts/build.ps1` 通过，
`build/Debug/CMakeFiles/NightMarketKitchen.dir/Classes/Plates/` 下生成了
`PlateSystem.cpp.obj`、`PlateSelfCheck.cpp.obj`，并链接出 `NightMarketKitchen.exe`。
提交 `5cca0bb`（4 个文件，287 insertions / 84 deletions）已推送 `feat/c-plate-cycle`。
`scripts/run.ps1` 与游戏内表现仍未验证（还没有调用方）。

> 注意：复制或另存时请保持 UTF-8 with BOM。用 VS Code 另存为「UTF-8」会去掉 BOM，构建会再次报 C4819；
> 用记事本另存为「ANSI」则会把中文变成 GBK，其他工具再看就乱码。

## 实验记录

初始条件统一为：默认构造 = 4 只净空盘、回收 3 秒、洗盘 3 秒。

| # | 分组 | 初始条件与操作 | 预期 | 实际 |
|---|---|---|---|---|
| 1 | 初始 | 默认构造；空编号装盘 | 4 只全净空、水槽空、不变量成立；空编号被拒且盘仍净空 | 通过（9 项） |
| 2 | 装菜 | 4 只依次装 101~104；重装、越界、找空盘 | 全成功、无净盘；重装被拒且保留原菜；越界拒绝；报 `NoFreePlate` | 通过（12 项） |
| 3 | 交单 | 交 0~3 号盘；同一盘再交 | 各读出自己的编号；交后清空；同盘不能再交；待回收不能装菜 | 通过（11 项） |
| 4 | 回收 | `update(2.9)`、`update(0.2)`；脏盘装菜 | 2.9 秒仍待回收，3.1 秒变脏盘，计时清零；脏盘装菜被拒 | 通过（5 项） |
| 5 | 水槽 | 脏盘入槽；再放第二只；正在洗的盘再入槽 | 入槽成功、水槽记录盘号；第二只报 `SinkOccupied`；正在洗的报 `PlateNotDirty` | 通过（11 项） |
| 6 | 洗盘 | 按住 2 秒、松开、暂停、再按 1 秒、取走 | 进度 2.0 保留；暂停不推进；满 3 秒取走后盘净空、水槽清空 | 通过（10 项） |
| 7 | 再洗一只 | 洗第 2 只脏盘 | 两只净空，`findFreePlate` 返回 0 号 | 通过（5 项） |
| 8 | 暂停 | 待回收时 `update(0)`；洗盘中 `update(0,true)` | 回收计时与洗盘进度都冻结 | 通过（8 项） |
| 9 | 重开 | 在「待回收 + 正在洗」状态下 `reset()`，然后马上再用 | 全部净空、水槽清空、计时/进度归零、盘内容清空，重置后可直接装菜交单 | 通过（8 项） |
| 10 | 原型 2 只 | 2 只全装满→全交单→全变脏 | 数量是参数，规则仍自洽，总数恒为 2 | 通过（7 项） |
| 11 | 非法盘数 | 构造传 0 | 退回 4 只，不会变成「没有盘子」的死局 | 通过（3 项） |
| 12 | 关卡配置 5 只 | 5 只全装满；交一张单 | 5 只全净空→全装菜→无净盘；交单后 1 待回收 + 4 装菜，总数恒 5 | 通过（12 项） |
| 13 | 自定义时长 | 构造 `(2, 1.0f, 5.0f)`；回收 1 秒、洗盘 5 秒 | 0.9 秒不够、1.1 秒变脏；4.9 秒不能取、5.1 秒可取 | 通过（9 项） |
| 14 | 非法时长 | 构造 `(2, -1.0f, 0.0f)` | 退回默认 3 秒/3 秒，不会瞬间洗完 | 通过（1 项） |
| 15 | 非法调用 | 净空/装菜/待回收盘入水槽、取走；越界盘号；空指针 | 每种都返回对应原因，状态不变，总数守恒 | 通过（17 项） |
| 16 | 同一只盘两轮 | 1 只盘：装→交→回收→洗→再装→再交 | 两轮都完成，盘号不变，总数恒为 1 | 通过（17 项） |
| 17 | 暂停安全 | `update(-5)`、`update(NaN)` | 回收计时不推进，状态不变 | 通过（4 项） |
| 18 | 双拼同盘两件 | 同一只盘先装 801 再加 802；再加第三件；交单；洗回 | 两件都加得进、第三件报 `PlateFull`、件序保留；交单时两件一起清空；洗完盘仍为空 | 通过（21 项） |

（各项条数以 `[summary] 170 checks` 为准，表内为分组说明。）

## 交给 A 的接入方式（阶段 1 PR 里必须写）

```cpp
// GameScene::init() 末尾
#include "Plates/PlateSelfCheck.h"   // 若 include 目录是 Classes；同目录写法则是 "PlateSelfCheck.h"

const bool platesOk = nmk::RunPlateSelfCheck();
CCLOG("RunPlateSelfCheck: %s", platesOk ? "PASS" : "FAIL");
```

`RunPlateSelfCheck()` 全部通过打印 `SELFCHECK PASS` 并返回 `true`，有失败项逐条打印 `[FAIL]` 并返回 `false`。
它不进游戏循环，只在启动时跑一次，用来向老师证明规则真的对。

## CMakeLists.txt：本次不需要改

4 个文件在阶段 1 首次提 PR 时已经登记进 `GAME_HEADER` / `GAME_SOURCE`，
这次复核只改了文件内容，**文件名和路径都没变**，所以 `CMakeLists.txt` 一个字都不用动。
下面两行只作备查（首次登记时才需要）：

```cmake
list(APPEND GAME_HEADER  Classes/Plates/PlateSystem.h  Classes/Plates/PlateSelfCheck.h)
list(APPEND GAME_SOURCE  Classes/Plates/PlateSystem.cpp Classes/Plates/PlateSelfCheck.cpp)
```

## 未测项（不要写成已通过）

| 项 | 说明 |
|---|---|
| 游戏内表现 | 还没有调用方，等 A 的 `GameScene::init()` 接入后才有画面表现 |
| 仓库内构建 | 已通过：2026-12-06 19:07 `build.ps1` 成功，生成 `NightMarketKitchen.exe`；`run.ps1` 与游戏内画面仍未验证（没有调用方） |
| `SinkStation` / `OrderSystem` / `GameHUD` | 属阶段 3 及以后，本轮只留了 `tryBeginWash` / `tryFinishWash` 与只读查询接口 |
| 双拼整盘判定 | 盘子已支持同盘两件（`tryAddItem` / `itemCount` / `item`）；「这两件是不是正好一份招牌双拼」由阶段 5 的菜谱/订单判定，本轮未实现 |
| 盘数最终值 | 4/5 是试玩起点，不是老师规定；试玩后按实际手感调，只改关卡配置里的数字 |
