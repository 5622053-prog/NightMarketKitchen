#include "Gameplay/CuttingBoard.h"
#include "Gameplay/FoodRules.h"

#include <algorithm>
#include <cmath>

namespace nmk
{
namespace
{
constexpr float kCutSeconds = 2.0f;

// === [本步新增：第五阶段] begin ===
// 允许一份需要切配的生食材。
bool CanChop(const Item& item)
{
    if (item.IsEmpty() ||
        item.kind != Item::Kind::Piece ||
        item.count != 1)
    {
        return false;
    }

    const FoodPiece& piece = item.parts[0];
    const IngredientRule rule = RuleOf(piece.id);
    return rule.requiresCut &&
        piece.cut == CutState::Whole &&
        piece.cook == CookState::Raw &&
        std::isfinite(piece.heatSeconds) &&
        piece.heatSeconds >= 0.0f &&
        piece.heatSeconds < rule.cookSeconds;
}
// === [本步新增：第五阶段] end ===
}

// 判断切配台是否为空
bool CuttingBoard::IsEmpty() const
{
    return _slot.IsEmpty();
}

// 返回台上食材 空台返回 nullptr 只读
const Item* CuttingBoard::Peek() const
{
    return _slot.Peek();
}

// 判断台上的食材是否已经切好
bool CuttingBoard::IsCut() const
{
    const Item* item = Peek();
    return item != nullptr &&
        item->kind == Item::Kind::Piece &&
        item->count == 1 &&
        item->parts[0].cut == CutState::Cuted;
}

// 返回切配进度 0 到 1 空台返回 0
float CuttingBoard::CutProgress() const
{
    if (IsEmpty())
    {
        return 0.0f;
    }
    if (IsCut())
    {
        return 1.0f;
    }
    const float progress = _cutSeconds / kCutSeconds;
    return progress > 1.0f ? 1.0f : progress;
}

// 放一份可切配的生食材 失败时不改变台面和调用方物品
FoodResult CuttingBoard::Put(const Item& item)
{
    if (item.IsEmpty())
    {
        return FoodResult::NoItemToPut;
    }
    if (!_slot.IsEmpty())
    {
        return FoodResult::SlotOccupied;
    }
    // === [本步新增：第五阶段] begin ===
    if (!CanChop(item))
    // === [本步新增：第五阶段] end ===
    {
        return FoodResult::InvalidFood;
    }

    const FoodResult result = _slot.Put(item);
    if (result == FoodResult::Ok)
    {
        _cutSeconds = 0.0f;
    }
    return result;
}

// 按 dt 秒推进切配 cuttingHeld 表示玩家是否按住切配键
void CuttingBoard::Update(float dt, bool cuttingHeld)
{
    Item* item = _slot.Peek();
    if (item == nullptr || item->count != 1)
    {
        return;
    }

    FoodPiece& piece = item->parts[0];
    if (piece.cut == CutState::Cuted ||
        piece.cook != CookState::Raw ||
        !cuttingHeld ||
        !(dt > 0.0f) ||
        !std::isfinite(dt))
    {
        return;
    }

    _cutSeconds = std::min(kCutSeconds, _cutSeconds + dt);
    if (_cutSeconds >= kCutSeconds)
    {
        piece.cut = CutState::Cuted;
    }
}

// 取出台上食材到空手接收方 失败时不改变双方物品
FoodResult CuttingBoard::Take(Item& receiver)
{
    if (_slot.IsEmpty())
    {
        return FoodResult::SlotEmpty;
    }
    if (!receiver.IsEmpty())
    {
        return FoodResult::ReceiverOccupied;
    }

    const FoodResult result = _slot.Take(receiver);
    if (result == FoodResult::Ok)
    {
        _cutSeconds = 0.0f;
    }
    return result;
}

// 清空切配台
void CuttingBoard::Clear()
{
    _slot.Clear();
    _cutSeconds = 0.0f;
}
}
