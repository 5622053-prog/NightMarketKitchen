# 阶段 8 C 验收记录

- 分支：`stage8/c-release`
- 基线：`release/stage8-final` / `bc04048`
- C 提交：
  - `411c151` 订单与计分边界测试
  - `02cda3d` 发布包漏图修复
  - `2f1eece` 更新 240 秒与双订单说明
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

## 二、仍待人工验收

- 7 / 8 / 9 分结果页：未达标 / 达标 / 达标；
- 提前到 8 分不结束，继续得分不封顶；
- 重开后分数、完成单数、盘子、手持全部清零；
- 四盘循环：四只净盘用完、脏盘回收、洗净再用、不丢盘/不复制；
- 两关九菜实际通玩；
- 第二关烤位与双加热位；
- 两单、双锅加热暂停 5 秒后继续，订单/加工/洗盘不偷跑；
- 最终整合后的候选包异机解压验证。

## 三、仍待整合

- B 的 `stage8/b-progress` 尚未看到；
- A 必须先合 B，再合 C；
- 最终 Release 要在 A 整合后从 `release/stage8-final` 重新构建；
- 当前 C 分支的 Stage8 包不能作为最终提交包；
- C 的最终答辩材料待准备。
