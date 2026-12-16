#include "Gameplay/MushroomBox.h"
#include "Gameplay/FoodRules.h"

namespace nmk
{
// 向空手接收方发放一份整块生香菇 手中有物返回 ReceiverOccupied
FoodResult MushroomBox::Take(Item& receiver) const
{
    if (!receiver.IsEmpty())
    {
        return FoodResult::ReceiverOccupied;
    }
    receiver = MakePiece(IngredientId::Mushroom);
    return FoodResult::Ok;
}
}
