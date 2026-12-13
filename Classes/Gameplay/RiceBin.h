#pragma once
#include "Gameplay/FoodTypes.h"

namespace nmk
{
// 提供可直接下锅的生米饭
class RiceBin
{
public:
    // 向空手接收方发放一份生米饭 手中有物返回 ReceiverOccupied
    FoodResult Take(Item& receiver) const;
};
}
