#include "World/KitchenLayout.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace nmk
{
namespace
{
// 把字符映射为工位类型，未知字符默认视作空桌
StationKind KindFromChar(char ch)
{
    switch (ch)
    {
    case 'H':
        return StationKind::EmptyTable;
    // === [本步新增：第五阶段] begin ===
    case 'Q': return StationKind::PepperBin;
    case 'M': return StationKind::MushroomBin;
    case 'G': return StationKind::Grill;
    // === [本步新增：第五阶段] end ===
    case 'R':
        return StationKind::RiceBin;
    case 'E':
        return StationKind::EggCrate;
    case 'B':
        return StationKind::BeefBox;
    case 'K':
        return StationKind::CuttingBoard;
    case 'W':
        return StationKind::Wok;
    case 'S':
        return StationKind::ServingCounter;
    case 'A':
        return StationKind::PlatingStation;
    case 'X':
        return StationKind::TrashBin;
    case 'D':
        return StationKind::DirtyReturn;
    case 'L':
        return StationKind::WashSink;
    case 'P':
        return StationKind::PlateRack;
    default:
        return StationKind::EmptyTable;
    }
}

// 返回工位的简短英文名称（部分带编号）
const char* LabelFromKind(StationKind kind)
{
    switch (kind)
    {
    case StationKind::EmptyTable:
        return "Table";
    // === [本步新增：第五阶段] begin ===
    case StationKind::PepperBin: return "Pepper Bin";
    case StationKind::MushroomBin: return "Mushroom Bin";
    case StationKind::Grill: return "Grill";
    // === [本步新增：第五阶段] end ===
    case StationKind::RiceBin:
        return "Rice Bin";
    case StationKind::EggCrate:
        return "Egg Crate";
    case StationKind::BeefBox:
        return "Beef Box";
    case StationKind::CuttingBoard:
        return "Cutting Board";
    case StationKind::Wok:
        return "Wok";
    case StationKind::ServingCounter:
        return "Serving Window";
    case StationKind::PlatingStation:
        return "Plating Station";
    case StationKind::TrashBin:
        return "Trash Bin";
    case StationKind::DirtyReturn:
        return "Dirty Return";
    case StationKind::WashSink:
        return "Wash Sink";
    case StationKind::PlateRack:
        return "Plate Rack";
    }
    return "Station";
}
} // namespace

// === [本步新增：第五阶段] begin ===
const std::array<const char*, kLevel1Rows>& MapFor(LevelId level)
{
    // 严格对照《双地图设计与三人分工》第 2 页：第一关 街口炒饭摊（共 6 张空桌 H，双锅 W，两侧皆可绕行）
    static const std::array<const char*, kLevel1Rows> kMap = {{
        "HREBKWW.S",
        "........A",
        "........H",
        "...HHH...",
        ".........",
        ".X..DLPH."
    }};
    // 巷尾炭烤摊。炭架放在中岛，备料在后排，左右都能绕行。
    static const std::array<const char*, kLevel1Rows> kGrillMap = {{
        "HQMBKH.AS",
        ".........",
        "..HGGH...",
        ".........",
        ".........",
        "X.H.DLP.H"
    }};
    return level == LevelId::Grill ? kGrillMap : kMap;
}

SpawnPoint SpawnFor(LevelId level)
{
    if (level == LevelId::Grill) return {4.0f, 3.0f};
    return {kLevel1SpawnX, kLevel1SpawnZ};
}
// === [本步新增：第五阶段] end ===

// === [本步新增：第五阶段] begin ===
std::vector<StationCell> BuildStations(LevelId level)
{
    std::vector<StationCell> stations;
    const auto& map = MapFor(level);
    int tableCounter = 0;
    int wokCounter = 0;

    for (int row = 0; row < kLevel1Rows; ++row)
    {
        for (int col = 0; col < kLevel1Cols; ++col)
        {
            const char ch = map[row][col];
            if (ch == '.')
            {
                continue;
            }

            StationCell cell;
            cell.kind = KindFromChar(ch);
            cell.col = col;
            cell.row = row;
            cell.label = LabelFromKind(cell.kind);
            if (cell.kind == StationKind::EmptyTable)
            {
                cell.subIndex = tableCounter++;
            }
            else if (cell.kind == StationKind::Wok || cell.kind == StationKind::Grill)
            {
                cell.subIndex = wokCounter++;
            }
            stations.push_back(cell);
        }
    }

    return stations;
}

bool CanStandAt(float x, float z, LevelId level)
{
    // 角色碰撞半径与工位半宽沿用原型已验证手感，确保不穿墙桌且可贴边顺滑移动
    constexpr float kPlayerRadius = 0.24f;
    constexpr float kStationHalfExtent = 0.47f;

    if (x < -0.5f + kPlayerRadius ||
        x > static_cast<float>(kLevel1Cols) - 0.5f - kPlayerRadius ||
        z < -0.5f + kPlayerRadius ||
        z > static_cast<float>(kLevel1Rows) - 0.5f - kPlayerRadius)
    {
        return false;
    }

    const auto& map = MapFor(level);
    for (int row = 0; row < kLevel1Rows; ++row)
    {
        for (int col = 0; col < kLevel1Cols; ++col)
        {
            if (map[row][col] == '.')
            {
                continue;
            }
            const float dx = std::max(std::abs(x - static_cast<float>(col)) - kStationHalfExtent, 0.0f);
            const float dz = std::max(std::abs(z - static_cast<float>(row)) - kStationHalfExtent, 0.0f);
            if (dx * dx + dz * dz < kPlayerRadius * kPlayerRadius)
            {
                return false;
            }
        }
    }
    return true;
}

// === [本步新增：第五阶段] end ===

int FindTargetStation(const std::vector<StationCell>& stations,
                      float x,
                      float z,
                      float faceX,
                      float faceZ)
{
    // 在交互半径内先要求面朝工位方向（点积阈值），再用前方探测点挑选最接近的一格
    constexpr float kMaxInteractDistSq = 1.28f * 1.28f;
    constexpr float kMinFacingDot = 0.55f;

    const float probeX = x + faceX * 0.55f;
    const float probeZ = z + faceZ * 0.55f;

    int bestIndex = -1;
    float bestProbeDistSq = std::numeric_limits<float>::max();

    for (int i = 0; i < static_cast<int>(stations.size()); ++i)
    {
        const float cx = static_cast<float>(stations[i].col);
        const float cz = static_cast<float>(stations[i].row);
        const float dx = cx - x;
        const float dz = cz - z;
        const float distSq = dx * dx + dz * dz;
        if (distSq > kMaxInteractDistSq || distSq < 1e-6f)
        {
            continue;
        }

        const float dist = std::sqrt(distSq);
        const float dot = (dx * faceX + dz * faceZ) / dist;
        if (dot <= kMinFacingDot)
        {
            continue;
        }

        const float pdx = cx - probeX;
        const float pdz = cz - probeZ;
        const float probeDistSq = pdx * pdx + pdz * pdz;
        if (probeDistSq < bestProbeDistSq)
        {
            bestProbeDistSq = probeDistSq;
            bestIndex = i;
        }
    }

    return bestIndex;
}
} // namespace nmk
