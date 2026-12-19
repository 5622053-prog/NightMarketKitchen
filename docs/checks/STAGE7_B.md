# 第七阶段 B 验收记录（进行中）

分支：`stage7/b-art`。本小样从提交 `c064f9b` 建立；等第六阶段 PR 合入后需要把分支 rebase 到最新 `main`。

## 已完成的小样

- 用 Python 程序化生成低面数 OBJ + MTL + 纯色贴图，不依赖 Blender：
  - `Resources/stall/chef.obj`：1052 个三角面，含身体、头、耳朵、眼睛、口鼻、围裙、厨师帽。
  - `Resources/stall/plate_clean.obj`：192 个三角面，含盘底和凸起盘沿。
  - `Resources/stall/pepper_whole.obj` / `pepper_cut.obj` / `pepper_cooked.obj` / `pepper_burnt.obj`：整、切、熟、焦四种状态。
- 厨师由原来的多个 `round.c3t` 球体改为 `Sprite3D::create("stall/chef.obj")`，保留手持挂件与碰撞/工位逻辑。
- 手持净盘改用 `plate_clean.obj`；单件青椒按整/切/熟/焦切换独立 OBJ 挂件，其他食材暂时仍用球形占位。
- 保留 `setCameraMask(kWorldMask)`，模型正面为 +Z，与 `chef_` 的朝向逻辑一致。
- Release 构建成功；进入第一关后能看到带颜色的厨师模型。

## 本机验证

| 项目 | 结果 |
| --- | --- |
| `python scripts/generate_stage7_sample_models.py` | 6 个 OBJ 生成成功 |
| Release 构建 | 成功，EXE 已更新 |
| 第一关加载 | 场景启动成功，自检全部通过 |
| 厨师模型 | 第一关画面中可见，毛色、围裙、帽子、口鼻有颜色 |
| 净盘/青椒 | 启动时 `CreateModel` 均返回非空；已接入手持节点，待做交互截图 |

## Cocos2d-x 4.0 的 OBJ 材质注意点

本机实测发现：`Sprite3D` 读取 OBJ/MTL 时，只把 `map_Kd` 当贴图；MTL 的 `Kd` 不会自动变成模型颜色。如果 OBJ 没有 UV（`vt`），引擎还会选择无贴图材质，模型会整只显示成白色。

因此小样采用：

- 每个材质生成一张 8×8 纯色 PNG，并在 MTL 中写 `map_Kd`；
- 每个三角面写 `vt`，面索引使用 `v/vt/vn`。

后续用 Blender 导出时，也要确认 OBJ 带 UV、MTL 带 `map_Kd`，否则会重现“全白模型”。

## 尚未完成

- 五类食材的完整状态模型（米、蛋、牛肉、青椒、香菇）及盘上成品。
- 九道菜和 `BurntFood` 的独立视觉。
- 两个摊位的材质、地面、招牌、灯光统一。
- 去掉黄色指示球和实心高亮，只保留当前工位的细轮廓。
- 最终两摊截图、模型/资源来源记录、完整试玩记录与 PR。
