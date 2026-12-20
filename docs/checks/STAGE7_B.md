# 第七阶段 B 验收记录

分支：`stage7/b-art`（从 `c064f9b` 建立；已推送并创建 PR #19；等第六阶段 PR #18 合入后需要把分支 rebase 到最新 `main`）。

B 的范围：厨师、净盘/脏盘、五类食材的状态、九道菜与焦食、当前工位细轮廓、两摊材质/地面/招牌/灯光。A 的摄像机、通道、碰撞、路线检查，以及 C 的窗口、HUD、订单、计时、菜单等逻辑均未改动。

## 交付内容

### 1. 程序化模型（不依赖 Blender）

模型由 `scripts/generate_stage7_sample_models.py` 生成，全部是低面数 OBJ + MTL + 纯色贴图；没有下载第三方模型或贴图。

| 类别 | 文件 | 说明 |
| --- | --- | --- |
| 厨师 | `chef.obj` | 1052 三角面，毛色、围裙、帽子、眼睛、口鼻 |
| 盘子 | `plate_clean.obj` / `plate_dirty.obj` | 净盘白边；脏盘保留形状并有污渍 |
| 当前工位 | `station_outline.obj` | 48 三角面，细轮廓；不再使用黄色球和实心高亮 |
| 青椒 | `pepper_whole/cut/cooked/burnt.obj` | 整、切、熟、焦 |
| 米饭 | `rice_raw/cooked/burnt.obj` | 生米、熟饭、焦饭 |
| 鸡蛋 | `egg_raw/cooked/burnt.obj` | 生蛋、煎蛋、焦蛋 |
| 牛肉 | `beef_whole/cut/cooked/burnt.obj` | 整块、厚片、熟肉、焦肉 |
| 香菇 | `mushroom_whole/cut/cooked/burnt.obj` | 整朵、切片、熟、焦 |
| 九道菜 | `dish_fried_egg`、`dish_fried_rice`、`dish_egg_fried_rice`、`dish_beef_fried_rice`、`dish_beef_egg_fried_rice`、`dish_grilled_pepper`、`dish_grilled_mushroom`、`dish_pepper_beef_skewer`、`dish_mushroom_beef_skewer` | 每道菜独立模型，白盘白边 |
| 焦食 | `dish_burnt.obj` | 保持盘形，食物和盘面变暗 |
| 招牌 | `sign_rice.obj` / `sign_grill.obj` | 平面招牌，贴图由 `scripts/generate_stage7_signs.ps1` 生成 |

当前生成器共生成 32 个 OBJ；招牌脚本再生成 2 个 OBJ 和 2 张招牌 PNG。

烤青椒成品 `dish_grilled_pepper.obj` 使用熟青椒颜色；烤香菇成品 `dish_grilled_mushroom.obj` 使用与 `mushroom_cooked.obj` 一致的切块熟香菇造型。

### 2. 场景接入

- `GameScene` 增加 `EnsureModel`：按状态切换模型路径，手、空桌、切菜板、两口锅、装盘台、原料箱都使用对应 OBJ。
- 原料箱里的三个占位球改为对应原料的模型。
- 净盘架、脏盘回收台和水槽盘也改用 `plate_clean.obj` / `plate_dirty.obj`；水槽洗完后切回净盘模型。
- 移除黄色 `markerBall_`；当前工位只保留 `station_outline.obj` 细轮廓。
- 厨师、盘子、食材、菜品均保持正面 +Z，并保留 `kWorldMask` 相机遮罩。
- 不改变工位坐标、碰撞尺寸、地图布局、九道菜规则和按键绑定。

### 3. 两摊环境

| 项目 | 街口炒饭摊（Rice） | 巷尾炭烤摊（Grill） |
| --- | --- | --- |
| 雨棚 | 番茄红 + 奶油白 | 砖红 + 奶油白 |
| 柜体/台面 | 暖木色柜体 + 奶油色台面 | 砖红柜体 + 浅灰米色台面 |
| 地面 | 暖木/奶油棋盘格 | 低饱和灰/米棋盘格 |
| 灯光 | 暖白方向光 + 中性偏暖环境光 | 偏铜色方向光 + 较低环境光 |
| 烤架 | — | 炭灰炉体、炭灰炉条、铜橙色火光 |
| 招牌 | “夜市厨房 / 街口炒饭摊” | “夜市厨房 / 巷尾炭烤摊” |
| 背景 | `#2B2231` | `#2B2231` |

## 本机验证

| 项目 | 结果 |
| --- | --- |
| `python scripts/generate_stage7_sample_models.py` | 32 个 OBJ 生成成功 |
| `powershell -ExecutionPolicy Bypass -File scripts/generate_stage7_signs.ps1` | 2 张招牌 PNG、2 个招牌 OBJ 生成成功 |
| `build\Release\build-local.cmd` | 返回 0，Release EXE 更新 |
| 启动自检 | 现有 Food/Plate/Pickup/FriedEgg/Order/Stage4/Recipe/Stage4Order 自检通过，日志出现 `SELFCHECK PASS` |
| 第一关正常开局 | 厨师、原料箱模型、招牌、暖木环境、当前工位细轮廓可见；无黄色球 |
| 第二关正常开局 | 砖红雨棚、炭灰烤架与铜色火光、招牌、灰地面、厨师模型可见 |

### 截图

第一关正常开局（最终视觉，无临时摆放）：

![街口炒饭摊正常开局](images/stage7/stage7_rice_stall.png)

第二关正常开局：

![巷尾炭烤摊正常开局](images/stage7/stage7_grill_stall.png)

模型检查截图（临时摆放，仅用于核对模型；最终代码不保留该入口）：

![炒饭摊模型检查](images/stage7/stage7_rice_models.png)

![菜品模型检查 1](images/stage7/stage7_dishes_1.png)

![菜品模型检查 2](images/stage7/stage7_dishes_2.png)

烤青椒与烤香菇成品盘模型修复检查（临时摆放，仅用于核对模型）：

![烤青椒与烤香菇成品盘模型](images/stage7/stage7_grilled_fix.png)

厨师与手持净盘小样（模型检查截图裁切）：

![厨师与手持净盘](images/stage7/stage7_chef_sample.png)

## Cocos2d-x 4.0 的 OBJ 材质注意点

本机实测：`Sprite3D` 读取 OBJ/MTL 时只把 `map_Kd` 当作贴图，MTL 的 `Kd` 不会自动变成模型颜色；如果 OBJ 没有 UV（`vt`），引擎会选择无贴图材质，模型会整只显示成白色。

因此本阶段：

- 每个材质生成一张 8×8 纯色 PNG，并写入 `map_Kd`；
- 每个三角面写 `vt`，面索引使用 `v/vt/vn`；
- 招牌是带完整 0..1 UV 的平面，使用独立文字贴图。

后续如果改用 Blender 导出，也要确认 OBJ 带 UV、MTL 带 `map_Kd`，否则会重现“全白模型”。

## 复现命令

```powershell
# 在仓库根目录
python scripts\generate_stage7_sample_models.py
powershell -ExecutionPolicy Bypass -File scripts\generate_stage7_signs.ps1

# 构建
cmd /d /c "build\Release\build-local.cmd"

# 运行
build\Release\bin\NightMarketKitchen\NightMarketKitchen.exe
```

进入游戏后在关卡选择界面按 `1` 进入街口炒饭摊，按 `2` 进入巷尾炭烤摊。

## 尚待完成/依赖

- 第七阶段 PR #19 已创建（base `main`，head `stage7/b-art`），当前 diff 暂时包含第六阶段候选提交 `c064f9b`。
- 第六阶段 PR #18 合入后，把 `stage7/b-art` rebase 到最新 `main`，重新构建并 force-with-lease 推送，确认 PR #19 只保留阶段 7 B 的改动。
- 最终“同包二次运行记录”需要由 A/C 的完整流程试玩补上；B 侧已用启动自检和两摊截图验证美术资源加载。
