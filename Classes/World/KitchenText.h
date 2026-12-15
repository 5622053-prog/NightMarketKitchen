#pragma once
// === [本步新增：阶段4订单与计时界面] begin ===
#include "World/KitchenLayout.h"
#include "Gameplay/FoodTypes.h"
#include <string>

namespace nmk
{
// 菜名只用于显示。配方和实际分值始终查询 C 的规则。
inline const char* DishName(nmk::DishId dish)
{
    using nmk::DishId;
    switch (dish)
    {
    case DishId::FriedEgg: return "煎蛋";
    case DishId::FriedRice: return "炒饭";
    case DishId::EggFriedRice: return "蛋炒饭";
    case DishId::BeefFriedRice: return "牛肉炒饭";
    case DishId::BeefEggFriedRice: return "牛肉蛋炒饭";
    default: return "未知菜品";
    }
}

inline std::string PieceName(const nmk::FoodPiece& p)
{
    if (p.id == nmk::IngredientId::Rice) return "米饭";
    if (p.id == nmk::IngredientId::Egg) return "鸡蛋";
    return p.cut == nmk::CutState::Cuted ? "牛肉丁" : "整块牛肉";
}

inline const char* StationName(StationKind kind)
{
    switch (kind)
    {
    case StationKind::RiceBin: return "米饭箱";
    case StationKind::EggCrate: return "蛋筐";
    case StationKind::BeefBox: return "牛肉箱";
    case StationKind::CuttingBoard: return "砧板";
    case StationKind::Wok: return "炒锅";
    case StationKind::ServingCounter: return "出餐口";
    case StationKind::PlatingStation: return "装盘台";
    case StationKind::TrashBin: return "垃圾桶";
    case StationKind::DirtyReturn: return "回收台";
    case StationKind::WashSink: return "水槽";
    case StationKind::PlateRack: return "净盘架";
    default: return "桌子";
    }
}
}
// === [本步新增：阶段4订单与计时界面] end ===
