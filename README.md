# 夜市厨房 NightMarketKitchen

程序设计范式课程项目。玩家控制小动物厨师，在三分钟内备料、烹饪、装盘并交付订单。两关各自独立计时，目标 8 分。

| 关卡 | 玩法 |
| --- | --- |
| 1 街口炒饭摊 | 煎蛋、炒饭、蛋炒饭、牛肉炒饭、牛肉蛋炒饭。牛肉先切。 |
| 2 巷尾炭烤摊 | 烤青椒、烤香菇、青椒牛肉拼盘、香菇牛肉拼盘。青椒直接烤，牛肉与香菇先切。 |

## 直接试玩

Windows Release 包完整解压后运行 `NightMarketKitchen.exe`。保留旁边的 DLL、Resources 和许可证目录。窗口名为 **Night Market Kitchen**。

| 按键 | 操作 |
| --- | --- |
| 1 / 2 | 在选关画面选择关卡 |
| WASD | 移动并调整朝向 |
| E | 取放、装盘、交单 |
| 长按 F | 在砧板切配或在水槽洗盘 |
| P | 暂停或继续 |
| R | 重开当前关 |
| M | 在暂停或结算画面返回选关 |

空净盘可放到普通桌或装盘台，也可端着净盘对准锅、烤位或桌上熟食直接装盘。两份原料的菜在同一个加热位制作；第一关每口锅最多三份，第二关每个烤位最多两份。焦食可以装盘，出餐不给分，倒掉后原盘可以洗净再用。

## 从源码构建

本项目使用 Cocos2d-x 4.0 原生 C++ 接口。Windows 构建需要 Visual Studio 的「使用 C++ 的桌面开发」工作负载、随附的 CMake 与 Ninja、Python 3。仓库使用 Git 管理。脚本默认从 `C:\Dev\cocos2d-x-4.0` 找 SDK，可用 `-EngineRoot` 指向实际目录。构建脚本会选择 Windows x86 工具链。

在仓库根目录打开 PowerShell，逐条执行：

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\build.ps1 -Configuration Release
powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\run.ps1 -Configuration Release
```

看到 `BUILD_OK` 后再运行。可把两处 `Release` 换成 `Debug` 调试。若 SDK 在其他位置，先为第一条命令追加 `-EngineRoot "实际目录"`。CMake 会从本机 SDK 读取引擎和依赖。

从 Release 构建生成 ZIP：

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\package-release.ps1
```

默认写入 `build/dist`，可通过 `-OutputDirectory` 更改。不同候选包用不同 `-PackageName`，便于按提交号核对试玩反馈。制作团队正式提交包时，先在对应源码提交构建，再运行打包脚本。

B 的加工与失败保留自检：

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\selftest_stage6.ps1
```

## 项目材料

- [架构、三项 C++ 特性与答辩演示](docs/PROJECT.md)
- [第五阶段验收](docs/checks/STAGE5.md)
- [第六阶段验收与试玩反馈](docs/checks/STAGE6.md)
- [B 第六阶段加工与集成检查](docs/checks/STAGE6_B.md)
- [第三方资源与许可](docs/THIRD_PARTY.txt)
- [AI 采用范围](docs/ai/A_SCENE_AI.txt)、[成员已有记录](docs/ai/AI_USAGE.txt)
