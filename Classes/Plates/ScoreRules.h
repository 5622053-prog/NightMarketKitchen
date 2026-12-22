// Classes/Plates/ScoreRules.h
// 两关九道菜的分值集中在这里，订单结算与界面共用同一套规则。

#ifndef NIGHTMARKETKITCHEN_PLATES_SCORERULES_H
#define NIGHTMARKETKITCHEN_PLATES_SCORERULES_H

#include "Gameplay/FoodTypes.h"

namespace nmk {

// 初始建议分值；试玩后只改这里
constexpr int kFriedEggScore = 1;
constexpr int kFriedRiceScore = 1;
constexpr int kEggFriedRiceScore = 2;
constexpr int kBeefFriedRiceScore = 3;
constexpr int kBeefEggFriedRiceScore = 4;
constexpr int kGrilledPepperScore = 1;
constexpr int kGrilledMushroomScore = 2;
constexpr int kPepperBeefScore = 3;
constexpr int kMushroomBeefScore = 4;

// 按菜品返回分值；未知菜品返回 0
int ScoreForDish(DishId dish);

}  // namespace nmk

#endif  // NIGHTMARKETKITCHEN_PLATES_SCORERULES_H
