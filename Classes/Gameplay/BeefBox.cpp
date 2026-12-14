#include "Gameplay/BeefBox.h"
#include "Gameplay/FoodRules.h"

namespace nmk
{
// 向空手接收方发放一份整块生牛肉 手中有物返回 ReceiverOccupied
FoodResult BeefBox::Take(Item& receiver) const
{
    if (!receiver.IsEmpty())
    {
        return FoodResult::ReceiverOccupied;
    }
    receiver = MakePiece(IngredientId::Beef);
    return FoodResult::Ok;
}
}
