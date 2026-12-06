#pragma once
#include "Gameplay/FoodTypes.h"

namespace nmk
{
// 一种食材的加工参数
struct IngredientRule
{
    float cookSeconds; // 由生变熟所需的累计受热秒数
    float burnSeconds; // 烧焦所需的累计受热秒数 必须大于 cookSeconds
    bool requiresCut;  // 是否必须先在砧板切好才能下锅
};

// 返回某种食材的加工参数 未知食材返回永不熟的兜底规则
IngredientRule RuleOf(IngredientId id);

// 按 dt 秒推进一件食材的累计受热 并更新生熟焦状态
void AdvanceHeat(FoodPiece& piece, float dt, bool onHeat);

// 判断这一件现在能不能下锅
bool CanHeat(const FoodPiece& piece);

// 判断这一件是不是已熟且未焦
bool IsReadyToPlate(const FoodPiece& piece);

// 判断整个物品是不是每一件都已熟且未焦 成菜要求菜品编号有效
bool IsReadyToPlate(const Item& item);

// 构造一件整块的生食材
Item MakePiece(IngredientId id);

// 构造一根由两件生食材组成的串
Item MakeSkewer(IngredientId first, IngredientId second);
}
