#include "Gameplay/PepperBox.h"
#include "Gameplay/FoodRules.h"

namespace nmk
{
// 向空手接收方发放一份整颗生青椒 手中有物返回 ReceiverOccupied
FoodResult PepperBox::Take(Item& receiver) const
{
    if (!receiver.IsEmpty())
    {
        return FoodResult::ReceiverOccupied;
    }
    receiver = MakePiece(IngredientId::Pepper);
    return FoodResult::Ok;
}
}
