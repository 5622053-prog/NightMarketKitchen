#include "Gameplay/TrashBin.h"

namespace nmk
{
// 丢弃手持食材 空手返回 NoItemToPut
FoodResult TrashBin::Discard(Item& item) const
{
    if (item.IsEmpty())
    {
        return FoodResult::NoItemToPut;
    }
    item = Item{};
    return FoodResult::Ok;
}
}
