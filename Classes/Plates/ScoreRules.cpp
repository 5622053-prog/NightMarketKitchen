// Classes/Plates/ScoreRules.cpp
// 两关九道菜共用的分值查询。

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
        case DishId::GrilledPepper: return kGrilledPepperScore;
        case DishId::GrilledMushroom: return kGrilledMushroomScore;
        case DishId::PepperBeefSkewer: return kPepperBeefScore;
        case DishId::MushroomBeefSkewer: return kMushroomBeefScore;
        default:
            return 0;
    }
}

}  // namespace nmk
