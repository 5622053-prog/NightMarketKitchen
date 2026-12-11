#pragma once
#include "Gameplay/FoodTypes.h"
#include "Plates/PlateSystem.h"

namespace nmk
{
// 装盘台操作结果
enum class PlatingResult
{
    Ok = 0,
    NoPlate,
    StationOccupied,
    EmptyHand,
    NotReady,
    Burnt,
    PlateInvalid,
    PlateNotFree,
    PlateRejected
};

// 返回装盘台结果的英文名 供日志使用
const char* ToString(PlatingResult result);

// 记录台面净盘号并把手持熟煎蛋交给盘子系统的装盘台
class PlatingStation
{
public:
    // 判断台面是否已有盘子
    bool HasPlate() const;

    // 返回台面盘号 无盘返回 kInvalidPlateId
    PlateId PlateOnStation() const;

    // 放一只净盘到台面 失败时不改变台面
    PlatingResult PlacePlate(PlateId id, const PlateSystem& plates);

    // 取走台面盘子 成功才写入输出盘号并清空台面
    PlatingResult TakePlate(PlateId& out);

    // 把手中熟煎蛋装进台面净盘 成功才清空手中物品
    PlatingResult PlateFood(Item& hand, PlateSystem& plates);

    // 清空台面记录
    void Clear();

private:
    PlateId _plateId = kInvalidPlateId; // 台面盘号 无盘时为 kInvalidPlateId
};
}
