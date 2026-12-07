# 第一阶段本机集成验收

## 本次集成版本

- A 场景基础提交 c2fd288。
- B 最新分支提交 b632120。
- C 最新分支提交 ac99370。
- 集成分支 feat/a-scene-foundation。

## 实际执行与结果

- 使用 scripts/build.ps1 编译整个游戏，返回 BUILD_OK。
- 使用临时命令行入口实际调用 RunFoodSelfCheck 和 RunPlateSelfCheck。
- 食材自检通过，包括占用槽拒绝放入时保留调用方与槽内原物品。
- 餐盘自检输出 170 checks, 0 failed。
- 集成检查使用 B 的 MakeTag 编码熟煎蛋，调用 C 的 tryPlate 装入餐盘，
  再读回编号、菜品和熟度，结果通过。
- 命令行汇总为 STAGE1 food=PASS plates=PASS food_to_plate=PASS。
- 使用 scripts/run.ps1 启动游戏，实际观察窗口中央三行文字：
  Night Market - A / Food self-check: PASS / Plate self-check: PASS。

## 复查方法

在项目根目录运行：
powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\build.ps1
powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\run.ps1

场景初始化时会调用两份自检。任何一份失败，窗口相应一行显示 FAIL，
不能仅依据程序能启动就判断通过。临时命令行结果保存在本机
build/selftest/stage1-results.txt，build 目录由 Git 忽略。

## 团队收尾

本记录覆盖当前电脑的集成验证。GitHub main 尚未合入这份集成结果，
B、C 在各自电脑同步后启动的结果也待确认。三人全部验证通过后，
再按任务单把第一阶段标记为全组完成。

## 后续实现时的接口约定

B 的 FoodSlot::Put 采用值语义，成功后调用方负责清空原持有物；
失败保持双方内容。A 在第二阶段取放时必须遵守这一点。
C 的 findFreePlate 是查询，盘子位置的唯一记录和领取逻辑仍需第二阶段接入。
订单核对及实际厨房交互在后续阶段开发。