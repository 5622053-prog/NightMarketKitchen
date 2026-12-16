// Classes/Plates/LevelMenu.h
// 阶段 5：两关固定菜单（C 维护）
//
// 第一关「街口炒饭摊」只出五道炒饭菜；
// 第二关「巷尾炭烤摊」只出四道炭烤菜。
// 菜单只排 DishId，不重复实现配方；配方仍由 RecipeBook 判断。
//
// header-only，不新增 .cpp。

#ifndef NIGHTMARKETKITCHEN_PLATES_LEVELMENU_H
#define NIGHTMARKETKITCHEN_PLATES_LEVELMENU_H

#include <vector>

#include "Gameplay/FoodTypes.h"
#include "World/KitchenLayout.h"

namespace nmk {

// 返回该关卡的固定菜单；未知值按第一关处理。
inline const std::vector<DishId>& DishesForLevel(LevelId level) {
    static const std::vector<DishId> street{
        DishId::FriedEgg,
        DishId::FriedRice,
        DishId::EggFriedRice,
        DishId::BeefFriedRice,
        DishId::BeefEggFriedRice,
    };
    static const std::vector<DishId> grill{
        DishId::GrilledPepper,
        DishId::GrilledMushroom,
        DishId::PepperBeefSkewer,
        DishId::MushroomBeefSkewer,
    };
    return level == LevelId::Grill ? grill : street;
}

}  // namespace nmk

#endif  // NIGHTMARKETKITCHEN_PLATES_LEVELMENU_H
