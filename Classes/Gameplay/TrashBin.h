#pragma once
#include "Gameplay/FoodTypes.h"

namespace nmk
{
// 丢弃手持食材的垃圾桶
class TrashBin
{
public:
    // 丢弃手持食材 空手返回 NoItemToPut
    FoodResult Discard(Item& item) const;
};
}
