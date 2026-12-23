# 阶段 8 C 验收记录

- 分支：`stage8/c-release`
- 基线：`release/stage8-final` / `bc04048`
- C 提交：
  - `411c151` 订单与计分边界测试
  - `02cda3d` 发布包漏图修复
  - `2f1eece` 更新 240 秒与双订单说明
  - `4db3bea` 自检与发布包验收记录
- B 分支：`stage8/b-progress`，最新 `9fc8ede`
- 日期：2026-12-21

## 一、已通过

### 五个自检脚本

```text
selftest_food.ps1       SELFCHECK PASS / OK
selftest_pickup.ps1     SELFCHECK PASS / OK
selftest_fried_egg.ps1  SELFCHECK PASS / OK
selftest_cooking.ps1    实际调用 selftest_fried_egg，OK
selftest_stage4.ps1     SELFCHECK PASS / OK
```

说明：`selftest_cooking` 入口实际走 `selftest_fried_egg`，它证明的是煎蛋/加工规则，不是独立的烹饪全量验收。

### 订单自检

```text
RunStage4OrderSelfCheck    75 checks, 0 failed
SELFCHECK PASS
```

新增检查覆盖：

- 2 单上限；
- 两单不同菜只消对应单；
- 另一单继续计时；
- 同一盘重复交不得分；
- 两单同菜第一单过期只匹配第二单；
- 单料 55 秒、多料 70 秒。

### 发布包

```text
BUILD_OK              Release
PACKAGE_OK            NightMarketKitchen-Stage8.zip
PACKAGE_VERIFY_OK     exe、home_fade、模型、README、VERSION、licenses 均存在
```

### C 本机临时整合分支实测

测试分支：`test/stage8-integration`（本地合并 B 和 C，未推送、不是最终发布分支）

- 第二关青椒牛肉拼盘交单成功，得分 3 / 8；
- 四只净盘依次使用后，脏盘能回收、洗净归还，净盘架恢复到 4 只；
- 无匹配订单时出餐被拒绝，不消单、不得分、不吞盘；
- 暂停页“继续（P）/ 重开（R）/ 返回主页（M）”正常；
- 暂停等待 5 秒后继续：局时、订单、加热进度和洗盘进度没有偷跑；
- B 的 1 号锅加热进度、可取、已焦/可清理在临时整合分支中显示正常。

## 二、B 的连续进度验收（C 在整合后复测）

B 的 `stage8/b-progress` 已由 A 合入，C 的 `stage8/c-release` 随后合入。B 用新的进度控件替代阶段 7 的旧火候文字：

- 两处加热位同时显示进度；
- 空位隐藏；
- 放入后增长，走远仍可看到两处火候；
- 分次加料按最慢一份计算；
- 全熟显示“可取”；
- 焦食显示“已焦/可清理”；
- 取走/清理后对应进度清空，另一处继续；
- 砧板、水槽进度；
- 不遮挡订单卡、角色和底部提示。

C 不再修改 `GameHud.cpp` 里的进度控件，也不恢复旧的 `fireLabel_`。

## 三、最终整合与收口

- A 已先将 B 的 `stage8/b-progress`（`9fc8ede`）合入，再合入 C 的 `stage8/c-release`（`55da2b7`）；
- 第八阶段首次整合版本为 `72268c5`，对应 `release/stage8-final`；
- A 的最终整合验收见 `docs/checks/STAGE8_A.md`，其中记录整合校验、7/8/9 分结果、提前达标继续营业和重开检查；
- B 的两处进度、走远查看和加工模型由 A/B 的最终验收记录核对；
- C 的五脚本、75 项订单自检、Release 构建和 Stage8 发布包验证见本文件前面各节。

## 四、9215ad9 包本机 Windows 验收

- 日期：2026-12-23
- 测试机：Windows 11 x64，系统版本 10.0.26300
- 包：NightMarketKitchen-9215ad9.zip
- VERSION：Source commit 9215ad9；EXE SHA256 F6FE9BF91682851D8DC8A1E67B34898AB4039CE40D3854F4B6BE9D28E8095DC2
- 解压到新目录后直接运行 NightMarketKitchen.exe，保留同目录 DLL 和 Resources

实际检查结果：

- [x] 主页背景、角色和场景模型显示正常；
- [x] F11 全屏后再按 F11 返回，窗口缩放正常，主页/设置/选摊按钮可点击；
- [x] 炒饭摊一局：取料、加工、装盘、正确交单、回收和洗盘完成；
- [x] 两口锅同时加热，走远仍能分辨两条加热进度；
- [x] 炭烤摊一局：烤青椒、烤香菇、两种牛肉拼盘、回收和洗盘完成；
- [x] 两处烤位同时加热，走远仍能分辨两条加热进度；
- [x] 按 P 暂停 5 秒后继续，局时、订单、加热和洗盘没有继续推进；
- [x] 到时显示达标/未达标结果，重开清零，返回主页正常。

结论：本机 Windows 验收通过。
