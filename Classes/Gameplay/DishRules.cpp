#include "Gameplay/DishRules.h"
#include "Gameplay/FoodRules.h"

namespace nmk
{
namespace
{
// 判断食材是否处于可以成菜的熟且未焦状态
bool IsCookedPiece(const FoodPiece& piece)
{
    return piece.cook == CookState::Cooked;
}
}

// 把一份已经全部成熟且未焦的锅中食材转换成指定菜品 失败时不改变输出
FoodResult MakeCookedDish(const Item& source, DishId dish, Item& out)
{
    if (source.IsEmpty())
    {
        return FoodResult::NoItemToPut;
    }
    if (dish == DishId::None)
    {
        return FoodResult::InvalidFood;
    }
    if (source.kind != Item::Kind::Piece)
    {
        return FoodResult::InvalidFood;
    }
    if (source.count < 1 || source.count > 3)
    {
        return FoodResult::InvalidFood;
    }

    bool hasBurnt = false;
    for (int i = 0; i < source.count; i++)
    {
        if (source.parts[i].cook == CookState::Burnt)
        {
            hasBurnt = true;
        }
    }
    if (hasBurnt)
    {
        return FoodResult::BurntFood;
    }
    for (int i = 0; i < source.count; i++)
    {
        if (!IsCookedPiece(source.parts[i]))
        {
            return FoodResult::NotReadyToPlate;
        }
    }

    Item next;
    next.kind = Item::Kind::Dish;
    next.count = source.count;
    next.dish = dish;
    for (int i = 0; i < source.count; i++)
    {
        next.parts[i] = source.parts[i];
    }
    out = next;
    return FoodResult::Ok;
}

// 返回成菜对应的盘子编号 无效成菜返回 kEmptyFoodTag
FoodTag DishTag(const Item& dish)
{
    if (dish.kind != Item::Kind::Dish ||
        dish.dish == DishId::None ||
        dish.count < 1 ||
        dish.count > 3)
    {
        return kEmptyFoodTag;
    }
    for (int i = 0; i < dish.count; i++)
    {
        if (!IsCookedPiece(dish.parts[i]))
        {
            return kEmptyFoodTag;
        }
    }
    return MakeTag(dish.dish, CookState::Cooked);
}
}
