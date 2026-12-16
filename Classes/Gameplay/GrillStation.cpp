#include "Gameplay/GrillStation.h"
#include "Gameplay/FoodRules.h"

#include <algorithm>
#include <cmath>

namespace nmk
{
namespace
{
constexpr int kGrillCapacity = 2;

// 判断食材是不是第二关允许上烤位的三种原料之一
bool IsSupportedIngredient(IngredientId id)
{
    return id == IngredientId::Pepper ||
        id == IngredientId::Mushroom ||
        id == IngredientId::Beef;
}

// 判断一件食材能否进入烤位 生料和未完成组合中的熟料都保留原受热记录
bool CanEnterGrill(const FoodPiece& piece, bool allowCookedInCombo)
{
    if (!IsSupportedIngredient(piece.id) ||
        !std::isfinite(piece.heatSeconds) ||
        piece.heatSeconds < 0.0f)
    {
        return false;
    }

    const IngredientRule rule = RuleOf(piece.id);
    if (rule.requiresCut)
    {
        if (piece.cut != CutState::Cuted)
        {
            return false;
        }
    }
    else if (piece.cut != CutState::Whole)
    {
        return false;
    }

    if (piece.cook == CookState::Raw)
    {
        return piece.heatSeconds < rule.cookSeconds;
    }
    if (allowCookedInCombo && piece.cook == CookState::Cooked)
    {
        return piece.heatSeconds >= rule.cookSeconds &&
            piece.heatSeconds < rule.burnSeconds;
    }
    return false;
}

// 判断烤位内是否已经存在同一种原料
bool ContainsIngredient(const Item& contents, IngredientId id)
{
    for (int i = 0; i < contents.count; i++)
    {
        if (contents.parts[i].id == id)
        {
            return true;
        }
    }
    return false;
}
}

// 判断烤位是否为空
bool GrillStation::IsEmpty() const
{
    return _slot.IsEmpty();
}

// 返回烤位上的食材 空烤位返回 nullptr 只读
const Item* GrillStation::Peek() const
{
    return _slot.Peek();
}

// 返回烤位上的食材件数 空烤位返回 0
int GrillStation::Count() const
{
    const Item* item = Peek();
    return item == nullptr ? 0 : item->count;
}

// 返回整炉最慢一份食材的生到熟进度 空烤位返回 0
float GrillStation::CookProgress() const
{
    const int count = Count();
    if (count == 0)
    {
        return 0.0f;
    }

    float progress = 1.0f;
    for (int i = 0; i < count; i++)
    {
        progress = std::min(progress, CookProgress(i));
    }
    return progress;
}

// 返回第 index 份食材的生到熟进度 越界返回 0
float GrillStation::CookProgress(int index) const
{
    const Item* item = Peek();
    if (item == nullptr || index < 0 || index >= item->count)
    {
        return 0.0f;
    }

    const FoodPiece& piece = item->parts[index];
    const IngredientRule rule = RuleOf(piece.id);
    if (!(rule.cookSeconds > 0.0f))
    {
        return 1.0f;
    }
    const float progress = piece.heatSeconds / rule.cookSeconds;
    return progress > 1.0f ? 1.0f : progress;
}

// 判断每一份食材是否都已熟且未焦
bool GrillStation::AllCooked() const
{
    const Item* item = Peek();
    if (item == nullptr || item->count == 0)
    {
        return false;
    }
    for (int i = 0; i < item->count; i++)
    {
        if (item->parts[i].cook != CookState::Cooked)
        {
            return false;
        }
    }
    return true;
}

// 判断是否有食材已经烧焦
bool GrillStation::HasBurnt() const
{
    const Item* item = Peek();
    if (item == nullptr)
    {
        return false;
    }
    for (int i = 0; i < item->count; i++)
    {
        if (item->parts[i].cook == CookState::Burnt)
        {
            return true;
        }
    }
    return false;
}

// 放入单件生料或未完成的两件组合 失败时不改变烤位和调用方物品
FoodResult GrillStation::Put(const Item& item)
{
    if (item.IsEmpty())
    {
        return FoodResult::NoItemToPut;
    }
    if (item.kind != Item::Kind::Piece ||
        item.count < 1 ||
        item.count > kGrillCapacity)
    {
        return FoodResult::InvalidFood;
    }

    // 单件只收生料 未完成的两件组合可以携带已熟但未焦的部分继续烤
    bool hasRawPart = false;
    for (int i = 0; i < item.count; i++)
    {
        if (!CanEnterGrill(item.parts[i], item.count > 1))
        {
            return FoodResult::InvalidFood;
        }
        if (item.parts[i].cook == CookState::Raw)
        {
            hasRawPart = true;
        }
    }
    if (item.count > 1 && !hasRawPart)
    {
        return FoodResult::InvalidFood;
    }

    // 多件输入自身不能有重复原料
    for (int i = 0; i < item.count; i++)
    {
        for (int j = i + 1; j < item.count; j++)
        {
            if (item.parts[i].id == item.parts[j].id)
            {
                return FoodResult::DuplicateIngredient;
            }
        }
    }

    Item* contents = _slot.Peek();
    if (contents == nullptr)
    {
        return _slot.Put(item);
    }

    if (contents->kind != Item::Kind::Piece)
    {
        return FoodResult::InvalidFood;
    }
    if (contents->count + item.count > kGrillCapacity)
    {
        // 复用 A/C 现有的满槽结果，避免改动共享的 FoodResult 枚举。
        return FoodResult::WokFull;
    }
    if (HasBurnt())
    {
        return FoodResult::BurntFood;
    }

    // 新料不能与烤位上已有的原料重复
    for (int i = 0; i < item.count; i++)
    {
        if (ContainsIngredient(*contents, item.parts[i].id))
        {
            return FoodResult::DuplicateIngredient;
        }
    }

    Item next;
    next.kind = Item::Kind::Piece;
    next.count = contents->count + item.count;
    for (int i = 0; i < contents->count; i++)
    {
        next.parts[i] = contents->parts[i];
    }
    for (int i = 0; i < item.count; i++)
    {
        next.parts[contents->count + i] = item.parts[i];
    }
    *contents = next;
    return FoodResult::Ok;
}

// 按 dt 秒推进每一份食材的受热状态
void GrillStation::Update(float dt)
{
    Item* item = _slot.Peek();
    if (item == nullptr)
    {
        return;
    }
    for (int i = 0; i < item->count; i++)
    {
        AdvanceHeat(item->parts[i], dt, true);
    }
}

// 一次取出烤位上的全部食材到空手接收方 失败时不改变双方物品
FoodResult GrillStation::Take(Item& receiver)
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

// 清空烤位并丢弃内容
void GrillStation::Clear()
{
    _slot.Clear();
}
}
