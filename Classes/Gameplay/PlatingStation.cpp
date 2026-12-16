#include "Gameplay/PlatingStation.h"
#include "Gameplay/DishRules.h"
#include "Gameplay/FriedEggDish.h"

namespace nmk
{
// 返回装盘台结果的英文名 供日志使用
const char* ToString(PlatingResult result)
{
    switch (result)
    {
    case PlatingResult::Ok:
        return "Ok";
    case PlatingResult::NoPlate:
        return "NoPlate";
    case PlatingResult::StationOccupied:
        return "StationOccupied";
    case PlatingResult::EmptyHand:
        return "EmptyHand";
    case PlatingResult::NotReady:
        return "NotReady";
    case PlatingResult::Burnt:
        return "Burnt";
    case PlatingResult::PlateInvalid:
        return "PlateInvalid";
    case PlatingResult::PlateNotFree:
        return "PlateNotFree";
    case PlatingResult::PlateRejected:
        return "PlateRejected";
    }
    return "Unknown";
}

// 判断台面是否已有盘子
bool PlatingStation::HasPlate() const
{
    return _plateId != kInvalidPlateId;
}

// 返回台面盘号 无盘返回 kInvalidPlateId
PlateId PlatingStation::PlateOnStation() const
{
    return _plateId;
}

// 放一只净盘到台面 失败时不改变台面
PlatingResult PlatingStation::PlacePlate(PlateId id, const PlateSystem& plates)
{
    if (HasPlate())
    {
        return PlatingResult::StationOccupied;
    }
    if (!plates.isValidId(id))
    {
        return PlatingResult::PlateInvalid;
    }
    if (plates.state(id) != PlateState::Free)
    {
        return PlatingResult::PlateNotFree;
    }
    _plateId = id;
    return PlatingResult::Ok;
}

// 取走台面盘子 成功才写入输出盘号并清空台面
PlatingResult PlatingStation::TakePlate(PlateId& out)
{
    if (!HasPlate())
    {
        return PlatingResult::NoPlate;
    }
    out = _plateId;
    _plateId = kInvalidPlateId;
    return PlatingResult::Ok;
}

// 把手中熟煎蛋装进台面净盘 成功才清空手中物品
PlatingResult PlatingStation::PlateFood(Item& hand, PlateSystem& plates)
{
    if (!HasPlate())
    {
        return PlatingResult::NoPlate;
    }
    if (hand.IsEmpty())
    {
        return PlatingResult::EmptyHand;
    }

    Item dish;
    switch (MakeFriedEggDish(hand, dish))
    {
    case FoodResult::Ok:
        break;
    case FoodResult::NoItemToPut:
        return PlatingResult::EmptyHand;
    case FoodResult::NotReadyToPlate:
        return PlatingResult::NotReady;
    case FoodResult::BurntFood:
        return PlatingResult::Burnt;
    case FoodResult::SlotOccupied:
    case FoodResult::SlotEmpty:
    case FoodResult::ReceiverOccupied:
    case FoodResult::InvalidFood:
    case FoodResult::WokFull:
    case FoodResult::DuplicateIngredient:
        return PlatingResult::NotReady;
    }

    const PlateResult result = plates.tryPlate(_plateId, FriedEggTag(dish));
    switch (result)
    {
    case PlateResult::Ok:
        hand = Item{};
        return PlatingResult::Ok;
    case PlateResult::InvalidPlateId:
        return PlatingResult::PlateInvalid;
    case PlateResult::PlateNotFree:
        return PlatingResult::PlateNotFree;
    case PlateResult::NoFoodToPlate:
    case PlateResult::PlateNotLoaded:
    case PlateResult::PlateNotDirty:
    case PlateResult::PlateNotWashing:
    case PlateResult::SinkOccupied:
    case PlateResult::WashNotFinished:
    case PlateResult::PlateFull:
    case PlateResult::NoFreePlate:
        return PlatingResult::PlateRejected;
    }
    return PlatingResult::PlateRejected;
}

// 把手中全部成熟的锅中食材按指定菜品装盘 成功才清空手中物品
// === [本步新增：普通桌装盘] begin ===
PlatingResult PlatingStation::PlateDish(Item& hand, DishId dish, PlateSystem& plates)
{
    return PlateDishOnPlate(_plateId, hand, dish, plates);
}

PlatingResult PlatingStation::PlateDishOnPlate(PlateId id, Item& hand, DishId dish, PlateSystem& plates)
{
    if (id == kInvalidPlateId)
    {
        return PlatingResult::NoPlate;
    }
    if (hand.IsEmpty())
    {
        return PlatingResult::EmptyHand;
    }

    Item serving;
    switch (MakeCookedDish(hand, dish, serving))
    {
    case FoodResult::Ok:
        break;
    case FoodResult::NoItemToPut:
        return PlatingResult::EmptyHand;
    case FoodResult::BurntFood:
        return PlatingResult::Burnt;
    case FoodResult::NotReadyToPlate:
    case FoodResult::InvalidFood:
    case FoodResult::SlotOccupied:
    case FoodResult::SlotEmpty:
    case FoodResult::ReceiverOccupied:
    case FoodResult::WokFull:
    case FoodResult::DuplicateIngredient:
        return PlatingResult::NotReady;
    }

    const PlateResult result = plates.tryPlate(id, DishTag(serving));
    switch (result)
    {
    case PlateResult::Ok:
        hand = Item{};
        return PlatingResult::Ok;
    case PlateResult::InvalidPlateId:
        return PlatingResult::PlateInvalid;
    case PlateResult::PlateNotFree:
        return PlatingResult::PlateNotFree;
    case PlateResult::NoFoodToPlate:
    case PlateResult::PlateNotLoaded:
    case PlateResult::PlateNotDirty:
    case PlateResult::PlateNotWashing:
    case PlateResult::SinkOccupied:
    case PlateResult::WashNotFinished:
    case PlateResult::PlateFull:
    case PlateResult::NoFreePlate:
        return PlatingResult::PlateRejected;
    }
    return PlatingResult::PlateRejected;
}

// === [本步新增：普通桌装盘] end ===

// 清空台面记录
void PlatingStation::Clear()
{
    _plateId = kInvalidPlateId;
}
}
