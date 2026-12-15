#include "Gameplay/RiceBin.h"
#include "Gameplay/FoodRules.h"

namespace nmk
{
// 向空手接收方发放一份生米饭 手中有物返回 ReceiverOccupied
FoodResult RiceBin::Take(Item& receiver) const
{
    if (!receiver.IsEmpty())
    {
        return FoodResult::ReceiverOccupied;
    }
    receiver = MakePiece(IngredientId::Rice);
    return FoodResult::Ok;
}
}
