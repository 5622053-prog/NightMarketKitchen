#pragma once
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
    // === [本步新增：第五阶段] begin ===
    case DishId::GrilledPepper: return "烤青椒";
    case DishId::GrilledMushroom: return "烤香菇";
    case DishId::PepperBeefSkewer: return "青椒牛肉拼盘";
    case DishId::MushroomBeefSkewer: return "香菇牛肉拼盘";
    // === [本步新增：第五阶段] end ===
    default: return "未知菜品";
    }
}

inline std::string PieceName(const nmk::FoodPiece& p)
{
    if (p.id == nmk::IngredientId::Rice) return "米饭";
    if (p.id == nmk::IngredientId::Egg) return "鸡蛋";
    // === [本步新增：第五阶段] begin ===
    if (p.id == nmk::IngredientId::Pepper) return "青椒";
    if (p.id == nmk::IngredientId::Mushroom)
        return p.cut == nmk::CutState::Cuted ? "香菇丁" : "整朵香菇";
    // === [本步新增：第五阶段] end ===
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
    // === [本步新增：第五阶段] begin ===
    case StationKind::PepperBin: return "青椒筐";
    case StationKind::MushroomBin: return "香菇筐";
    case StationKind::Grill: return "炭烤位";
    // === [本步新增：第五阶段] end ===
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
// === [本步新增：第五阶段] begin ===

inline const char* LevelName(LevelId level)
{
    return level == LevelId::Grill ? "巷尾炭烤摊" : "街口炒饭摊";
}

inline const char* HeaterSuffix(LevelId level)
{
    return level == LevelId::Grill ? " 号烤位" : " 号锅";
}
// === [本步新增：第五阶段] end ===
}
