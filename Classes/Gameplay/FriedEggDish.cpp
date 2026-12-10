#include "Gameplay/FriedEggDish.h"
#include "Gameplay/FoodRules.h"

#include <cmath>

namespace nmk
{
namespace
{
// 判断食材是不是受热记录有效的整块熟鸡蛋
bool IsCookedWholeEgg(const FoodPiece& piece)
{
    return piece.id == IngredientId::Egg &&
        piece.cut == CutState::Whole &&
        piece.cook == CookState::Cooked &&
        piece.heatSeconds >= RuleOf(IngredientId::Egg).cookSeconds &&
        piece.heatSeconds < RuleOf(IngredientId::Egg).burnSeconds &&
        std::isfinite(piece.heatSeconds);
}
}

// 把一份整块熟鸡蛋转换成煎蛋 失败时不改变输出物品
FoodResult MakeFriedEggDish(const Item& source, Item& dish)
{
    if (source.IsEmpty())
    {
        return FoodResult::NoItemToPut;
    }
    if (source.kind == Item::Kind::Piece &&
        source.count == 1 &&
        source.parts[0].id == IngredientId::Egg &&
        source.parts[0].cook == CookState::Burnt)
    {
        return FoodResult::BurntFood;
    }
    if (source.kind != Item::Kind::Piece ||
        source.count != 1 ||
        !IsCookedWholeEgg(source.parts[0]))
    {
        return FoodResult::NotReadyToPlate;
    }

    Item next;
    next.kind = Item::Kind::Dish;
    next.count = 1;
    next.dish = DishId::FriedEgg;
    next.parts[0] = source.parts[0];
    dish = next;
    return FoodResult::Ok;
}

// 返回煎蛋的盘子编号 非煎蛋返回 kEmptyFoodTag
FoodTag FriedEggTag(const Item& dish)
{
    if (dish.kind != Item::Kind::Dish ||
        dish.count != 1 ||
        dish.dish != DishId::FriedEgg ||
        !IsCookedWholeEgg(dish.parts[0]))
    {
        return kEmptyFoodTag;
    }
    return MakeTag(DishId::FriedEgg, CookState::Cooked);
}
}
