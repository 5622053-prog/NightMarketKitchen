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

// === [本步新增：第五阶段] begin ===
// 两张地图共用格子尺寸，地图和碰撞读取同一关卡。
enum class LevelId { Rice, Grill };
struct SpawnPoint { float x; float z; };
SpawnPoint SpawnFor(LevelId level);

// === [本步新增：第五阶段] end ===
// 工位类型枚举：第一关实际有 18 个工位（含 6 张空桌）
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
    PlateRack,      // 净盘架
    // === [本步新增：第五阶段] begin ===
    PepperBin,      // 青椒筐
    MushroomBin,    // 香菇筐
    Grill           // 炭烤位
    // === [本步新增：第五阶段] end ===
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

// === [本步新增：第五阶段] begin ===
// 点为通道，其余字符为工位。两张图均按行列顺序编号空桌和加热位。
const std::array<const char*, kLevel1Rows>& MapFor(LevelId level);
std::vector<StationCell> BuildStations(LevelId level);
bool CanStandAt(float x, float z, LevelId level = LevelId::Rice);
// === [本步新增：第五阶段] end ===

// 按角色位置与单位朝向筛选距离足够近且最面对的一格工位，返回 stations 下标，未命中返回 -1
int FindTargetStation(const std::vector<StationCell>& stations,
                      float x,
                      float z,
                      float faceX,
                      float faceZ);
} // namespace nmk
