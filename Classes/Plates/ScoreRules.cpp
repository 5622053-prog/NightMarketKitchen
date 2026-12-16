// Classes/Plates/ScoreRules.cpp
// 阶段 4：五道菜分值实现。

#include "ScoreRules.h"

namespace nmk {

int ScoreForDish(DishId dish) {
    switch (dish) {
        case DishId::FriedEgg:
            return kFriedEggScore;
        case DishId::FriedRice:
            return kFriedRiceScore;
        case DishId::EggFriedRice:
            return kEggFriedRiceScore;
        case DishId::BeefFriedRice:
            return kBeefFriedRiceScore;
        case DishId::BeefEggFriedRice:
            return kBeefEggFriedRiceScore;
        // === [本步新增：第五阶段] begin ===
        case DishId::GrilledPepper: return kGrilledPepperScore;
        case DishId::GrilledMushroom: return kGrilledMushroomScore;
        case DishId::PepperBeefSkewer: return kPepperBeefScore;
        case DishId::MushroomBeefSkewer: return kMushroomBeefScore;
        // === [本步新增：第五阶段] end ===
        default:
            return 0;
    }
}

}  // namespace nmk
