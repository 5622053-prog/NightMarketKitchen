#pragma once
#include "Gameplay/FoodTypes.h"

namespace nmk
{
// 提供未切配的生青椒 青椒免切 可以直接上烤位
class PepperBox
{
public:
    // 向空手接收方发放一份整颗生青椒 手中有物返回 ReceiverOccupied
    FoodResult Take(Item& receiver) const;
};
}
