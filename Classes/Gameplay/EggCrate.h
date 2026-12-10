#pragma once
#include "Gameplay/FoodTypes.h"

namespace nmk
{
// 提供生鸡蛋的鸡蛋箱 每次只向空手接收方发放一份
class EggCrate
{
public:
    // 向空手接收方发放一份生鸡蛋 手中有物返回 ReceiverOccupied
    FoodResult Take(Item& receiver) const;
};
}
