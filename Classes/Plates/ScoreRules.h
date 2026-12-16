// Classes/Plates/ScoreRules.h
// 阶段 4：五道菜的分值规则（C 维护）
//
// 依据：最终要求/夜市游戏_第四阶段三天工作方针.pdf 第 4 页
//   「煎蛋/炒饭各 1 分、蛋炒饭 2 分、牛肉炒饭 3 分、牛肉蛋炒饭 4 分」
//
// 注意：文档同时写明这些是“小组建议值，不是老师硬性规定”，试玩后只调参数。
// 因此分值集中放在本文件的常量里，OrderBook / GameScene 不写死数字。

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
// === [本步新增：第五阶段] begin ===
constexpr int kGrilledPepperScore = 1;
constexpr int kGrilledMushroomScore = 2;
constexpr int kPepperBeefScore = 3;
constexpr int kMushroomBeefScore = 4;
// === [本步新增：第五阶段] end ===

// 按菜品返回分值；未知菜品返回 0
int ScoreForDish(DishId dish);

}  // namespace nmk

#endif  // NIGHTMARKETKITCHEN_PLATES_SCORERULES_H
