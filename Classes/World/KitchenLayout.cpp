// === [本步新增：阶段3 3D斜俯视全工位与煎蛋洗盘闭环] begin ===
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

const std::array<const char*, kLevel1Rows>& Level1Map()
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
    return kMap;
}

std::vector<StationCell> BuildLevel1Stations()
{
    std::vector<StationCell> stations;
    const auto& map = Level1Map();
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
            else if (cell.kind == StationKind::Wok)
            {
                cell.subIndex = wokCounter++;
            }
            stations.push_back(cell);
        }
    }

    return stations;
}

bool CanStandAt(float x, float z)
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

    const auto& map = Level1Map();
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
// === [本步新增：阶段3 3D斜俯视全工位与煎蛋洗盘闭环] end ===
