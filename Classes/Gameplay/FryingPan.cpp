#include "Gameplay/FryingPan.h"
#include "Gameplay/FoodRules.h"

#include <algorithm>
#include <cmath>

namespace nmk
{
namespace
{
constexpr int kWokCapacity = 3;

// === [本步新增：第五阶段] begin ===
// 炒锅和炭烤位共用火候规则，食材来源由关卡地图限制。
bool IsSupportedIngredient(IngredientId id)
{
    return id == IngredientId::Rice ||
        id == IngredientId::Egg ||
        id == IngredientId::Beef ||
        id == IngredientId::Pepper ||
        id == IngredientId::Mushroom;
}
// === [本步新增：第五阶段] end ===

// 判断一件食材能否入锅 生料和未完成组合中的熟料都保留原受热记录
bool CanEnterWok(const FoodPiece& piece, bool allowCookedInCombo)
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

// 判断锅内是否已经存在同一种原料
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

// 切换炒锅/炭烤位模式。切换时清空内容，避免跨关残留。
void FryingPan::SetGrillMode(bool enabled)
{
    if (_grillMode == enabled)
    {
        return;
    }
    _grillMode = enabled;
    _slot.Clear();
    _grill.Clear();
}

// 当前是否为炭烤位模式
bool FryingPan::IsGrillMode() const
{
    return _grillMode;
}

// 判断锅内是否没有食材
bool FryingPan::IsEmpty() const
{
    return _grillMode ? _grill.IsEmpty() : _slot.IsEmpty();
}

// 返回锅内食材 空锅返回 nullptr 只读
const Item* FryingPan::Peek() const
{
    return _grillMode ? _grill.Peek() : _slot.Peek();
}

// 返回锅内食材件数 空锅返回 0
int FryingPan::Count() const
{
    if (_grillMode)
    {
        return _grill.Count();
    }
    const Item* item = Peek();
    return item == nullptr ? 0 : item->count;
}

// 返回整锅最慢一份食材的生到熟进度 空锅返回 0
float FryingPan::CookProgress() const
{
    if (_grillMode)
    {
        return _grill.CookProgress();
    }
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
float FryingPan::CookProgress(int index) const
{
    if (_grillMode)
    {
        return _grill.CookProgress(index);
    }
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

// 判断锅内每一份食材是否都已熟且未焦
bool FryingPan::AllCooked() const
{
    if (_grillMode)
    {
        return _grill.AllCooked();
    }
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

// 判断锅内是否有烧焦食材
bool FryingPan::HasBurnt() const
{
    if (_grillMode)
    {
        return _grill.HasBurnt();
    }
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

// 追加一件或一组食材 未完成组合可带熟料回锅 失败时不改变双方物品
FoodResult FryingPan::Put(const Item& item)
{
    if (_grillMode)
    {
        return _grill.Put(item);
    }
    if (item.IsEmpty())
    {
        return FoodResult::NoItemToPut;
    }
    if (item.kind != Item::Kind::Piece ||
        item.count < 1 ||
        item.count > kWokCapacity)
    {
        return FoodResult::InvalidFood;
    }

    // 单件仍只收生料；未完成的多件组合可以携带已熟但未焦的部分回锅续热
    bool hasRawPart = false;
    for (int i = 0; i < item.count; i++)
    {
        if (!CanEnterWok(item.parts[i], item.count > 1))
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
    if (contents->count + item.count > kWokCapacity)
    {
        return FoodResult::WokFull;
    }
    if (HasBurnt())
    {
        return FoodResult::BurntFood;
    }

    // 新料不能与锅内已有原料重复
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

// 按 dt 秒推进锅内每一份食材的受热状态
void FryingPan::Update(float dt)
{
    if (_grillMode)
    {
        _grill.Update(dt);
        return;
    }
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

// 取出锅内全部食材到空手接收方 失败时不改变双方物品
FoodResult FryingPan::Take(Item& receiver)
{
    if (_grillMode)
    {
        return _grill.Take(receiver);
    }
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
    _grill.Clear();
}
}
