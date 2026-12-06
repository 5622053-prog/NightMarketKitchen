#include "Gameplay/FoodSelfCheck.h"
#include "Gameplay/FoodRules.h"
#include "Gameplay/FoodSlot.h"
#include "Gameplay/FoodTypes.h"

#include <cmath>
#include <cstdio>
#include <limits>

namespace nmk
{
namespace
{
int g_fail = 0; // 累计失败条数

// 记录一条检查结果 失败时打印失败项并累加失败计数
void Check(bool ok, const char* what)
{
    if (!ok)
    {
        std::printf("[FAIL] %s\n", what);
        g_fail++;
    }
}

// 判断两个秒数是否相等 容差 1e-4
bool Near(float a, float b)
{
    return std::fabs(a - b) < 1e-4f;
}

// 返回一件已切好的生牛肉
FoodPiece MakeBeefCut()
{
    FoodPiece piece;
    piece.id = IngredientId::Beef;
    piece.cut = CutState::Cuted;
    return piece;
}
}

// 跑一遍食材规则的全部用例 全部通过返回 true 否则逐条打印失败项并返回 false
bool RunFoodSelfCheck()
{
    g_fail = 0;

    for (int i = 0; i < kIngredientCount; i++)
    {
        const IngredientRule rule = RuleOf(static_cast<IngredientId>(i));
        Check(rule.cookSeconds > 0.0f, "case1 cook seconds positive");
        Check(rule.burnSeconds > rule.cookSeconds, "case1 burn later than cook");
    }
    Check(Near(RuleOf(IngredientId::Rice).cookSeconds, 3.0f), "case1 rice 3s");
    Check(Near(RuleOf(IngredientId::Egg).cookSeconds, 2.0f), "case1 egg 2s");
    Check(Near(RuleOf(IngredientId::Beef).cookSeconds, 4.0f), "case1 beef 4s");
    Check(RuleOf(IngredientId::Beef).requiresCut, "case1 beef requires cut");
    Check(!RuleOf(IngredientId::Rice).requiresCut, "case1 rice needs no cut");
    Check(!RuleOf(IngredientId::Egg).requiresCut, "case1 egg needs no cut");
    Check(RuleOf(static_cast<IngredientId>(200)).cookSeconds > 1.0e8f,
        "case1 unknown ingredient fallback");

    FoodPiece beef = MakeBeefCut();
    Check(CanHeat(beef), "case2 cut beef can heat");

    FoodPiece wholeBeef;
    wholeBeef.id = IngredientId::Beef;
    Check(wholeBeef.cut == CutState::Whole, "case2 beef starts whole");
    Check(!CanHeat(wholeBeef), "case2 whole beef rejected");

    AdvanceHeat(beef, 2.0f, true);
    Check(beef.cook == CookState::Raw, "case3 beef raw at 2s");
    AdvanceHeat(beef, 2.0f, true);
    Check(beef.cook == CookState::Cooked, "case3 beef cooked at 4s");
    AdvanceHeat(beef, 5.0f, true);
    Check(beef.cook == CookState::Burnt, "case3 beef burnt at 9s");

    FoodPiece jump = MakeBeefCut();
    AdvanceHeat(jump, 100.0f, true);
    Check(jump.cook == CookState::Burnt, "case4 big step goes straight to burnt");
    Check(Near(jump.heatSeconds, RuleOf(IngredientId::Beef).burnSeconds),
        "case4 heat clamped at burn seconds");

    AdvanceHeat(jump, 100.0f, true);
    Check(Near(jump.heatSeconds, RuleOf(IngredientId::Beef).burnSeconds),
        "case5 burnt piece frozen");
    Check(!CanHeat(jump), "case5 burnt piece cannot heat again");

    FoodPiece idle = MakeBeefCut();
    AdvanceHeat(idle, 3.0f, true);
    AdvanceHeat(idle, 9.0f, false);
    Check(Near(idle.heatSeconds, 3.0f), "case6 off heat no progress");
    AdvanceHeat(idle, 0.0f, true);
    Check(Near(idle.heatSeconds, 3.0f), "case6 zero dt no progress");
    AdvanceHeat(idle, -5.0f, true);
    Check(Near(idle.heatSeconds, 3.0f), "case6 negative dt no progress");
    AdvanceHeat(idle, std::numeric_limits<float>::quiet_NaN(), true);
    Check(Near(idle.heatSeconds, 3.0f), "case6 NaN dt no progress");
    AdvanceHeat(idle, std::numeric_limits<float>::infinity(), true);
    Check(Near(idle.heatSeconds, 3.0f), "case6 infinite dt no progress");

    AdvanceHeat(idle, 1.0f, true);
    Check(idle.cook == CookState::Cooked, "case7 back to heat keeps progress");

    FoodPiece rice;
    rice.id = IngredientId::Rice;
    Check(CanHeat(rice), "case8 rice heats directly");
    AdvanceHeat(rice, 1.5f, true);
    Check(rice.cook == CookState::Raw, "case8 rice raw at 1.5s");
    AdvanceHeat(rice, 1.5f, true);
    Check(rice.cook == CookState::Cooked, "case8 rice cooked at 3s");

    FoodPiece egg;
    egg.id = IngredientId::Egg;
    AdvanceHeat(egg, 2.0f, true);
    Check(egg.cook == CookState::Cooked, "case8 egg cooked at 2s");
    AdvanceHeat(egg, 4.0f, true);
    Check(egg.cook == CookState::Burnt, "case8 egg burnt at 6s");

    Item skewer = MakeSkewer(IngredientId::Pepper, IngredientId::Beef);
    Check(skewer.kind == Item::Kind::Skewer, "case9 skewer kind");
    Check(skewer.count == 2, "case9 skewer has two pieces");
    Check(skewer.parts[0].id == IngredientId::Pepper, "case9 first piece pepper");
    Check(skewer.parts[1].id == IngredientId::Beef, "case9 second piece beef");
    Check(!IsReadyToPlate(skewer), "case9 raw skewer not ready");

    skewer.parts[0].cut = CutState::Cuted;
    skewer.parts[1].cut = CutState::Cuted;
    AdvanceHeat(skewer.parts[0], RuleOf(IngredientId::Pepper).cookSeconds, true);
    Check(!IsReadyToPlate(skewer), "case9 half-cooked skewer not ready");
    AdvanceHeat(skewer.parts[1], RuleOf(IngredientId::Beef).cookSeconds, true);
    Check(IsReadyToPlate(skewer), "case9 fully cooked skewer ready");

    FoodPiece burntEgg;
    burntEgg.id = IngredientId::Egg;
    AdvanceHeat(burntEgg, 6.0f, true);
    Check(burntEgg.cook == CookState::Burnt, "case10 egg burnt");
    Check(!IsReadyToPlate(burntEgg), "case10 burnt food not ready");
    Check(!IsReadyToPlate(Item{}), "case10 empty item not ready");

    Item dish;
    dish.kind = Item::Kind::Dish;
    dish.count = 1;
    dish.dish = DishId::FriedEgg;
    dish.parts[0].id = IngredientId::Egg;
    dish.parts[0].cook = CookState::Cooked;
    Check(IsReadyToPlate(dish), "case10 cooked dish ready");

    Item unknownDish = dish;
    unknownDish.dish = DishId::None;
    Check(!IsReadyToPlate(unknownDish), "case10 dish without id not ready");

    Check(MakeTag(DishId::None, CookState::Cooked) == kEmptyFoodTag,
        "case11 unknown dish maps to empty tag");
    for (int d = 1; d <= 8; d++)
    {
        for (int c = 0; c <= 2; c++)
        {
            const DishId dishId = static_cast<DishId>(d);
            const CookState cook = static_cast<CookState>(c);
            const FoodTag tag = MakeTag(dishId, cook);
            Check(tag != kEmptyFoodTag, "case11 real dish tag is never zero");
            Check(TagDish(tag) == dishId, "case11 tag round trips dish");
            Check(TagCook(tag) == cook, "case11 tag round trips cook");
        }
    }

    FoodSlot slot;
    Check(slot.IsEmpty(), "case12 new slot empty");
    Check(slot.Peek() == nullptr, "case12 peek empty returns null");

    const Item beefItem = MakePiece(IngredientId::Beef);
    Check(slot.Put(beefItem) == FoodResult::Ok, "case12 put ok");
    Check(slot.IsOccupied(), "case12 slot occupied");
    Check(slot.Peek() != nullptr && slot.Peek()->parts[0].id == IngredientId::Beef,
        "case12 slot holds beef");

    Item riceItem = MakePiece(IngredientId::Rice);
    const Item riceBefore = riceItem;
    Check(slot.Put(riceItem) == FoodResult::SlotOccupied, "case13 occupied slot rejected");
    Check(riceItem == riceBefore, "case13 caller item unchanged");
    Check(slot.Peek() != nullptr && slot.Peek()->parts[0].id == IngredientId::Beef,
        "case13 slot content unchanged");
    Check(slot.IsOccupied() && !riceItem.IsEmpty(), "case13 both items survive");

    Check(slot.Put(Item{}) == FoodResult::NoItemToPut, "case13 empty item rejected");
    Check(slot.Peek() != nullptr && slot.Peek()->parts[0].id == IngredientId::Beef,
        "case13 slot unchanged after empty put");

    Item occupied = MakePiece(IngredientId::Egg);
    const Item occupiedBefore = occupied;
    Check(slot.Take(occupied) == FoodResult::ReceiverOccupied,
        "case14 receiver occupied rejected");
    Check(occupied == occupiedBefore, "case14 receiver unchanged");
    Check(slot.IsOccupied() && slot.Peek()->parts[0].id == IngredientId::Beef,
        "case14 slot still holds beef");

    Item taken;
    Check(slot.Take(taken) == FoodResult::Ok, "case15 take ok");
    Check(taken.parts[0].id == IngredientId::Beef, "case15 taken is beef");
    Check(slot.IsEmpty(), "case15 slot empty after take");

    Item emptyOut;
    Check(slot.Take(emptyOut) == FoodResult::SlotEmpty, "case15 take from empty rejected");
    Check(emptyOut.IsEmpty(), "case15 nothing produced");

    Check(slot.Put(beefItem) == FoodResult::Ok, "case15 refill ok");
    slot.Clear();
    Check(slot.IsEmpty(), "case15 clear empties slot");

    FoodSlot pan;
    pan.Put(MakePiece(IngredientId::Rice));
    Check(pan.Peek() != nullptr, "case16 pan has rice");
    AdvanceHeat(pan.Peek()->parts[0], 3.0f, true);
    Check(pan.Peek()->parts[0].cook == CookState::Cooked, "case16 cook inside slot");

    if (g_fail == 0)
    {
        std::printf("SELFCHECK PASS\n");
        return true;
    }
    std::printf("SELFCHECK FAIL: %d case(s) failed\n", g_fail);
    return false;
}
}
