# 第八阶段整合与验收

[加工与九菜记录](STAGE8_B.md) · [订单与发布检查](STAGE8_C.md) · [规则和对象职责](../PROJECT.md)

统一起点 bc04048。依次合入 B 的 9fc8ede 和 C 的 55da2b7。窗口、菜单与订单显示由 C 参与实现，场景中的多食材模型和进度显示由 B 参与实现。

## 场景和模块协作

1. GameScene::init 创建场景并注册键盘事件。startLevel 选定地图，resetScene 恢复角色、手持物、工位、盘子和订单。
2. update 用同一时间步推进关卡和订单。先处理到期，再处理 E。移动按单位方向计算，分轴检查 CanStandAt；FindTargetStation 按距离与朝向选择工位。
3. 端盘面对锅按 E，handleInteract 分派到 interactWithWok。tryPlateFood 核对净盘和菜谱，成功后才清锅。焦食单独标记，允许清理。
4. interactWithServingCounter 调用 OrderBook::tryServe。订单簿匹配有效单、更新积分，场景同步盘子位置和手持状态。画面读取这些结果。

## 整合验证

Release 构建通过。独立测试程序链接本机 Release 对象，手动推进场景时间，25 项检查全部通过。覆盖启动自检汇总、两关初始订单、补单、暂停、返回选关、计时结束与重开。通过测试程序分别设置 7、8、9 分，核对提前继续营业、到时结果及重开状态。九菜制作依据 B 的实测记录。

现场复验时，两处同时加热，走到水槽查看进度，按 P 等待 5 秒再继续。用同一只盘尝试装入生食和熟菜，核对成功取走、失败保留。最后换一台电脑完整解压 ZIP，运行两关，核对主页、工位模型和结算页。

## AI 辅助范围

本轮 Codex 协助检查 GameScene.cpp、补充更新顺序和移动注释、调整 scripts/package-release.ps1 的临时目录隔离，并执行整合验证。相关对话随课程材料归档。
