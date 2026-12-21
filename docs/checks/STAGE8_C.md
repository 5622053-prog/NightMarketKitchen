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
- B 的 1 号锅加热进度、可取、已焦/可清理在临时整合分支中显示正常；两处同时加热与走远可见仍待补测。

## 二、B 的连续进度验收（C 在整合后复测）

B 的 `stage8/b-progress` 已推送，A 须先合 B 再合 C。B 用新的进度控件替代阶段 7 的旧火候文字：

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

## 三、仍待人工验收

- 7 / 8 / 9 分结果页：未达标 / 达标 / 达标；
- 提前到 8 分不结束，继续得分不封顶；
- 重开后分数、完成单数、盘子、手持全部清零；
- 两关九菜实际通玩；
- 第二关烤位、两处同时加热、走远可见火候；
- 最终整合后的候选包异机解压验证。

## 四、仍待整合

- B 的 `stage8/b-progress` 最新 `9fc8ede` 已推送，等待 A 合入；
- A 必须先合 B，再合 C；
- 最终 Release 要在 A 整合后从 `release/stage8-final` 重新构建；
- 当前 C 分支的 Stage8 包不能作为最终提交包；
- C 的最终答辩材料待准备。
