#include "Gameplay/FryingPan.h"
#include "Gameplay/FoodRules.h"

#include <cmath>

namespace nmk
{
namespace
{
// 判断物品是不是一份可下锅的整块生鸡蛋
bool IsWholeRawEgg(const Item& item)
{
    return !item.IsEmpty() &&
        item.kind == Item::Kind::Piece &&
        item.count == 1 &&
        item.parts[0].id == IngredientId::Egg &&
        item.parts[0].cut == CutState::Whole &&
        item.parts[0].cook == CookState::Raw &&
        item.parts[0].heatSeconds >= 0.0f &&
        item.parts[0].heatSeconds < RuleOf(IngredientId::Egg).cookSeconds &&
        std::isfinite(item.parts[0].heatSeconds);
}
}

// 判断锅内是否没有食材
bool FryingPan::IsEmpty() const
{
    return _slot.IsEmpty();
}

// 返回锅内食材 空锅返回 nullptr 只读
const Item* FryingPan::Peek() const
{
    return _slot.Peek();
}

// 返回从生到熟的进度 空锅返回 0 成熟或烧焦返回 1
float FryingPan::CookProgress() const
{
    const Item* item = Peek();
    if (item == nullptr)
    {
        return 0.0f;
    }
    const IngredientRule rule = RuleOf(item->parts[0].id);
    const float progress = item->parts[0].heatSeconds / rule.cookSeconds;
    return progress > 1.0f ? 1.0f : progress;
}

// 复制一份整块生鸡蛋入锅 失败时不改变锅内和调用方物品
FoodResult FryingPan::Put(const Item& item)
{
    if (item.IsEmpty())
    {
        return FoodResult::NoItemToPut;
    }
    if (!_slot.IsEmpty())
    {
        return FoodResult::SlotOccupied;
    }
    if (!IsWholeRawEgg(item))
    {
        return FoodResult::InvalidFood;
    }
    return _slot.Put(item);
}

// 按 dt 秒推进锅内食材的受热状态
void FryingPan::Update(float dt)
{
    Item* item = _slot.Peek();
    if (item != nullptr)
    {
        AdvanceHeat(item->parts[0], dt, true);
    }
}

// 取出锅内食材到空手接收方 失败时不改变双方物品
FoodResult FryingPan::Take(Item& receiver)
{
    if (_slot.IsEmpty())
    {
        return FoodResult::SlotEmpty;
    }
    if (!receiver.IsEmpty())
    {
        return FoodResult::ReceiverOccupied;
    }
    return _slot.Take(receiver);
}

// 清空锅内食材
void FryingPan::Clear()
{
    _slot.Clear();
}
}
