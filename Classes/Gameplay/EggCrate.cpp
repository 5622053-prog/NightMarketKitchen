#include "Gameplay/EggCrate.h"
#include "Gameplay/FoodRules.h"

namespace nmk
{
// 向空手接收方发放一份生鸡蛋 手中有物返回 ReceiverOccupied
FoodResult EggCrate::Take(Item& receiver) const
{
    if (!receiver.IsEmpty())
    {
        return FoodResult::ReceiverOccupied;
    }
    receiver = MakePiece(IngredientId::Egg);
    return FoodResult::Ok;
}
}
