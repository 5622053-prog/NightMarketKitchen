// Classes/Plates/ScoreRules.cpp
// 阶段 3：订单分值规则实现。

#include "ScoreRules.h"

namespace nmk {

int ScoreForDish(DishId dish) {
    switch (dish) {
        case DishId::FriedEgg:
            return kFriedEggScore;
        default:
            return 0;  // 阶段 3 只结算煎蛋；其它菜阶段 4 再加
    }
}

}  // namespace nmk
