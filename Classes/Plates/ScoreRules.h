// Classes/Plates/ScoreRules.h
// 阶段 3：订单分值规则（C 维护）
//
// 依据：最终要求/夜市游戏_第三阶段三人开发与验收任务单.pdf 第 2 页 C 部分
//   「煎蛋订单……匹配才消除订单、加分」
//
// 阶段 3 只有煎蛋 1 分；阶段 4 扩到五道菜时，只改 ScoreRules.cpp 的 switch，
// 其它文件不用动。

#ifndef NIGHTMARKETKITCHEN_PLATES_SCORERULES_H
#define NIGHTMARKETKITCHEN_PLATES_SCORERULES_H

#include "Gameplay/FoodTypes.h"

namespace nmk {

// 煎蛋的基础分（阶段 3 唯一一道菜）
constexpr int kFriedEggScore = 1;

// 按菜品返回分值；未知菜品返回 0（阶段 4 再补其它菜）
int ScoreForDish(DishId dish);

}  // namespace nmk

#endif  // NIGHTMARKETKITCHEN_PLATES_SCORERULES_H
