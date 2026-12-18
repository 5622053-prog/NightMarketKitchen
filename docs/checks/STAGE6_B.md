# 第六阶段 B：加工、提示与集成检查

基线：C 的第六阶段候选 `release/stage6-candidate` 提交 `c064f9b`。本分支只在其上补 B 的加工、容量和失败保留检查。
范围：`Classes/Gameplay/`、`Classes/World/GameScene.cpp` 的 B 加工分支、`scripts/`、`README.md` 构建说明。

## 与 C 候选的集成

C 的候选已经包含操作提示、装盘提示收敛、README 环境与构建说明、Release 打包脚本和总验收文档。B 在其上补：

- `FryingPan` 容量设置和 `GameScene` 的第二关烤位容量；
- `Stage6SelfCheck` 及 `scripts/selftest_stage6.ps1`；
- B 的第二关提示和 `docs/checks/STAGE6_B.md`；
- README 中第二关烤位容量和 B 自检入口。

## 本轮修复

1. `FryingPan` 增加容量设置：默认炒锅三份，第二关两个烤位在 `resetScene` 中设为两份。第三份入烤位返回 `WokFull`，源食材保留。
2. `interactWithWok` 的第二关提示改为：
   - 满位时显示“最多放两份食材”；
   - 焦料提示改为“可持净盘取出，焦食不能交单”；
   - 整块牛肉在第二关提示“不能上烤位”；
   - 熟食/焦食的末级提示改为“熟食请装盘，焦食请倒掉”。
3. README 在 C 候选已有的 Windows、Visual Studio、Python、PowerShell、Cocos2d-x 4.0 环境说明、Debug/Release 构建命令和 Release 打包说明上，补充第二关烤位容量和 B 自检入口。
4. 新增 `Stage6SelfCheck`，重点验证装盘失败时源食材和原盘都保留。

## 失败保留复核

`GameScene::tryPlateFood` 的顺序是：先检查盘号、盘状态，再检查配方/焦食，最后才在成功路径调用 `PlateDishOnPlate`；`interactWithWok` 和普通桌取菜只在 `tryPlateFood` 返回成功后才清空源食材。因此：

- 生食：`MakeCookedDish` 返回 `NotReady`，源食材保留，净盘保持 `Free`；
- 脏盘：`PlateSystem::tryPlate` 返回 `PlateNotFree`，源食材保留，盘保持 `Dirty`；
- 已装菜盘：返回 `PlateNotFree`，第二份源食材保留，盘内第一份不变；
- 无效盘号：返回 `NoPlate`，源食材不变。

## 自检

```text
selftest_stage6: OK
selftest_stage4: OK
selftest_food: OK
selftest_pickup: OK
selftest_fried_egg: OK
```

`Stage6SelfCheck` 共 28 个断言，覆盖生食、脏盘、已装菜盘、无效盘号、烤位容量和 `Item` 字段比较。

## 集成编译

```text
Debug:   BUILD_OK build\Debug\bin\NightMarketKitchen\NightMarketKitchen.exe
Release: BUILD_OK build\Release\bin\NightMarketKitchen\NightMarketKitchen.exe
```

## B 本人实机试玩（待填）

B 需要在本人电脑上打开同一个候选包，完成两关并补记提交号。程序化检查不能替代这一步。

- [ ] 第一关：煎蛋、炒饭、蛋炒饭、牛肉炒饭、牛肉蛋炒饭各出餐一次。
- [ ] 第二关：青椒直接烤；香菇、牛肉先切；两个烤位独立受热；熟/焦提示正确。
- [ ] 生食、脏盘、已装菜盘装盘失败时，源食材和原盘都还在。
- [ ] 第一关四只盘循环后，第五次取盘失败；第二关按该关卡盘数验证取盘上限；出餐、回收、洗盘可继续。
- [ ] 暂停、重开、返回选关、结算画面正常；最终包解压后可运行。

## 打包冒烟

B 在提交 `f73b7ac` 上运行 `scripts/package-release.ps1`，生成 `NightMarketKitchen-Stage6-B-f73b7ac.zip`；解压后 `VERSION.txt` 的 Source commit 为 `f73b7ac`，`NightMarketKitchen.exe` 可启动并保持运行。完整两关试玩和正式发布包由 C 在最终候选上重新执行。

## 交接

- B 的程序化自检、Debug/Release 构建已完成；B 本人两关实机试玩待补。
- C 需把 B 的 28 项并入总验收，生成正式 Release 包并解压复测，更新 `docs/checks/STAGE6.md` 的组内试玩表。
- A 仍需按任务书完成第二关场景 polish、选关/走位演示，并核对最终版本。
