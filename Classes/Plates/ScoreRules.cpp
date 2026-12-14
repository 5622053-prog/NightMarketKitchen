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
        default:
            return 0;  // 串串等阶段 5 菜品暂不结算
    }
}

}  // namespace nmk
