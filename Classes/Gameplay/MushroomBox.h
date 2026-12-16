#pragma once
#include "Gameplay/FoodTypes.h"

namespace nmk
{
// 提供尚未切配的生香菇 香菇必须先切再上烤位
class MushroomBox
{
public:
    // 向空手接收方发放一份整块生香菇 手中有物返回 ReceiverOccupied
    FoodResult Take(Item& receiver) const;
};
}
