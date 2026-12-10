// === [本步新增：阶段3 3D斜俯视全工位与煎蛋洗盘闭环] begin ===
#pragma once

#include <array>
#include <vector>

namespace nmk
{
// 第一关（街口炒饭摊）格子尺寸与玩家出生点（格子坐标，中心位于整格位置）
constexpr int kLevel1Cols = 9;
constexpr int kLevel1Rows = 6;
constexpr float kLevel1SpawnX = 4.0f;
constexpr float kLevel1SpawnZ = 2.0f;

// 工位类型枚举：覆盖第一关全部 17 个工位（含 6 张空桌与阶段四占位工位）
enum class StationKind
{
    EmptyTable = 0, // 空桌（共 6 张）
    RiceBin,        // 米饭箱（阶段四使用）
    EggCrate,       // 蛋筐
    BeefBox,        // 牛肉箱（阶段四使用）
    CuttingBoard,   // 切配台（阶段四使用）
    Wok,            // 炒锅（共 2 口）
    ServingCounter, // 出餐口
    PlatingStation, // 装盘台
    TrashBin,       // 垃圾桶
    DirtyReturn,    // 脏盘回收台
    WashSink,       // 洗盘水槽
    PlateRack       // 净盘架
};

// 单个工位的地图格描述
struct StationCell
{
    StationKind kind = StationKind::EmptyTable; // 工位类别
    int col = 0;                                // 所在列（0..8，对应 X）
    int row = 0;                                // 所在行（0..5，对应 Z）
    int subIndex = -1;                          // 空桌 0..5、双锅 0..1，其余为 -1
    const char* label = "";                     // 英文显示名称
};

// 返回第一关 9×6 字符布局底图（'.' 为通道，其余字符为对应工位）
const std::array<const char*, kLevel1Rows>& Level1Map();

// 根据底图生成第一关全部工位清单（按行列顺序编号空桌与双锅）
std::vector<StationCell> BuildLevel1Stations();

// 检查角色中心 (x, z) 是否可站立（含厨房外墙边界与所有工位圆-方碰撞阻挡）
bool CanStandAt(float x, float z);

// 按角色位置与单位朝向筛选距离足够近且最面对的一格工位，返回 stations 下标，未命中返回 -1
int FindTargetStation(const std::vector<StationCell>& stations,
                      float x,
                      float z,
                      float faceX,
                      float faceZ);
} // namespace nmk
// === [本步新增：阶段3 3D斜俯视全工位与煎蛋洗盘闭环] end ===
