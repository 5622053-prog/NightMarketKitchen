#pragma once
#include "Gameplay/FoodTypes.h"

namespace nmk
{
// 提供尚未切配的生牛肉
class BeefBox
{
public:
    // 向空手接收方发放一份整块生牛肉 手中有物返回 ReceiverOccupied
    FoodResult Take(Item& receiver) const;
};
}
