#include "Gameplay/FoodRules.h"

#include <cmath>

namespace nmk
{
// 返回某种食材的加工参数 未知食材返回永不熟的兜底规则
IngredientRule RuleOf(IngredientId id)
{
    switch (id)
    {
    case IngredientId::Rice:
        return {3.0f, 8.0f, false};
    case IngredientId::Egg:
        return {2.0f, 6.0f, false};
    case IngredientId::Beef:
        return {4.0f, 9.0f, true};
    case IngredientId::Pepper:
        return {3.0f, 7.0f, false};
    case IngredientId::Mushroom:
        return {3.0f, 7.0f, true};
    }
    return {1.0e9f, 1.0e9f, false};
}

// 按 dt 秒推进一件食材的累计受热 并更新生熟焦状态
void AdvanceHeat(FoodPiece& piece, float dt, bool onHeat)
{
    if (!onHeat || !(dt > 0.0f) || !std::isfinite(dt))
    {
        return;
    }
    if (piece.cook == CookState::Burnt)
    {
        return;
    }

    const IngredientRule rule = RuleOf(piece.id);
    piece.heatSeconds += dt;

    if (piece.heatSeconds >= rule.burnSeconds)
    {
        piece.heatSeconds = rule.burnSeconds;
        piece.cook = CookState::Burnt;
    }
    else if (piece.heatSeconds >= rule.cookSeconds)
    {
        piece.cook = CookState::Cooked;
    }
}

// 判断这一件现在能不能下锅
bool CanHeat(const FoodPiece& piece)
{
    if (piece.cook == CookState::Burnt)
    {
        return false;
    }
    const IngredientRule rule = RuleOf(piece.id);
    if (rule.requiresCut && piece.cut == CutState::Whole)
    {
        return false;
    }
    return true;
}

// 判断这一件是不是已熟且未焦
bool IsReadyToPlate(const FoodPiece& piece)
{
    return piece.cook == CookState::Cooked;
}

// 判断整个物品是不是每一件都已熟且未焦 成菜要求菜品编号有效
bool IsReadyToPlate(const Item& item)
{
    if (item.IsEmpty())
    {
        return false;
    }
    if (item.kind == Item::Kind::Dish)
    {
        return item.dish != DishId::None;
    }
    if (item.count == 0 || item.count > 3)
    {
        return false;
    }
    for (int i = 0; i < item.count; i++)
    {
        if (!IsReadyToPlate(item.parts[i]))
        {
            return false;
        }
    }
    return true;
}

// 构造一件整块的生食材
Item MakePiece(IngredientId id)
{
    Item item;
    item.kind = Item::Kind::Piece;
    item.count = 1;
    item.parts[0].id = id;
    return item;
}

// 构造一根由两件生食材组成的串
Item MakeSkewer(IngredientId first, IngredientId second)
{
    Item item;
    item.kind = Item::Kind::Skewer;
    item.count = 2;
    item.parts[0].id = first;
    item.parts[1].id = second;
    return item;
}
}
