#pragma once
#include "Gameplay/FoodTypes.h"

namespace nmk
{
// 把一份已经全部成熟且未焦的锅中食材转换成指定菜品 失败时不改变输出
FoodResult MakeCookedDish(const Item& source, DishId dish, Item& out);

// 返回成菜对应的盘子编号 无效成菜返回 kEmptyFoodTag
FoodTag DishTag(const Item& dish);
}
