#pragma once
#include "Gameplay/FoodTypes.h"

namespace nmk
{
// 把一份整块熟鸡蛋转换成煎蛋 失败时不改变输出物品
FoodResult MakeFriedEggDish(const Item& source, Item& dish);

// 返回煎蛋的盘子编号 非煎蛋返回 kEmptyFoodTag
FoodTag FriedEggTag(const Item& dish);
}
