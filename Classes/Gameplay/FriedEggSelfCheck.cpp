#include "Gameplay/FriedEggSelfCheck.h"
#include "Gameplay/FoodRules.h"
#include "Gameplay/FriedEggDish.h"
#include "Gameplay/FryingPan.h"
#include "Gameplay/PlatingStation.h"
#include "Gameplay/TrashBin.h"
#include "Plates/PlateSystem.h"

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

// 判断物品是不是字段完整的煎蛋
bool IsFriedEggDish(const Item& item)
{
    return item.kind == Item::Kind::Dish &&
        item.count == 1 &&
        item.dish == DishId::FriedEgg &&
        item.parts[0].id == IngredientId::Egg &&
        item.parts[0].cut == CutState::Whole &&
        item.parts[0].cook == CookState::Cooked;
}

}

// 跑一遍煎蛋流程的自检 全部通过返回 true 否则逐条打印失败项并返回 false
bool RunFriedEggSelfCheck()
{
    g_fail = 0;

    FryingPan pan;
    Check(pan.IsEmpty(), "case1 new pan empty");
    Check(pan.Peek() == nullptr, "case1 empty pan peek null");
    Check(Near(pan.CookProgress(), 0.0f), "case1 empty pan progress zero");

    Item emptyHand;
    Check(pan.Put(emptyHand) == FoodResult::NoItemToPut, "case1 empty item rejected");
    Check(pan.IsEmpty() && emptyHand.IsEmpty(), "case1 empty put changes nothing");

    Item egg = MakePiece(IngredientId::Egg);
    const Item eggBefore = egg;
    Check(pan.Put(egg) == FoodResult::Ok, "case1 raw egg enters pan");
    Check(pan.Peek() != nullptr && *pan.Peek() == eggBefore, "case1 pan holds egg copy");
    Check(egg == eggBefore, "case1 put does not clear caller");

    Item rice = MakePiece(IngredientId::Rice);
    const Item riceBefore = rice;
    Check(pan.Put(rice) == FoodResult::Ok, "case1 second ingredient enters pan");
    Check(pan.Count() == 2 && pan.Peek()->kind == Item::Kind::Piece,
        "case1 two ingredients stay a piece with two parts");
    Check(rice == riceBefore, "case1 second item unchanged");
    pan.Clear();

    Check(pan.Put(rice) == FoodResult::Ok, "case2 rice can enter empty pan");
    pan.Clear();
    Check(pan.IsEmpty() && rice == riceBefore, "case2 rice put leaves caller unchanged");

    Item cookedEgg = MakePiece(IngredientId::Egg);
    AdvanceHeat(cookedEgg.parts[0], 2.0f, true);
    Check(pan.Put(cookedEgg) == FoodResult::InvalidFood, "case2 cooked egg cannot reenter");
    Item burntEgg = MakePiece(IngredientId::Egg);
    AdvanceHeat(burntEgg.parts[0], 6.0f, true);
    Check(pan.Put(burntEgg) == FoodResult::InvalidFood, "case2 burnt egg cannot enter");
    Item cutEgg = MakePiece(IngredientId::Egg);
    cutEgg.parts[0].cut = CutState::Cuted;
    Check(pan.Put(cutEgg) == FoodResult::InvalidFood, "case2 cut egg rejected");
    Item skewer = MakeSkewer(IngredientId::Egg, IngredientId::Egg);
    Check(pan.Put(skewer) == FoodResult::InvalidFood, "case2 skewer rejected");
    Item badHeat = MakePiece(IngredientId::Egg);
    badHeat.parts[0].heatSeconds = std::numeric_limits<float>::quiet_NaN();
    Check(pan.Put(badHeat) == FoodResult::InvalidFood, "case2 NaN heat rejected");
    Item excessiveHeat = MakePiece(IngredientId::Egg);
    excessiveHeat.parts[0].heatSeconds = 100.0f;
    Check(pan.Put(excessiveHeat) == FoodResult::InvalidFood, "case2 abnormal raw heat rejected");
    Check(pan.IsEmpty(), "case2 all invalid inputs leave pan empty");

    pan.Update(100.0f);
    Check(pan.IsEmpty(), "case3 empty pan update is safe");
    Check(pan.Put(egg) == FoodResult::Ok, "case3 egg added for heat tests");
    pan.Update(0.0f);
    Check(Near(pan.Peek()->parts[0].heatSeconds, 0.0f), "case3 zero dt frozen");
    pan.Update(-1.0f);
    Check(Near(pan.Peek()->parts[0].heatSeconds, 0.0f), "case3 negative dt frozen");
    pan.Update(std::numeric_limits<float>::quiet_NaN());
    Check(Near(pan.Peek()->parts[0].heatSeconds, 0.0f), "case3 NaN dt frozen");
    pan.Update(std::numeric_limits<float>::infinity());
    Check(Near(pan.Peek()->parts[0].heatSeconds, 0.0f), "case3 infinite dt frozen");
    pan.Update(1.0f);
    Check(pan.Peek()->parts[0].cook == CookState::Raw, "case3 egg raw at one second");
    Check(Near(pan.CookProgress(), 0.5f), "case3 half cooked progress");
    pan.Update(1.0f);
    Check(pan.Peek()->parts[0].cook == CookState::Cooked, "case3 egg cooked at two seconds");
    Check(Near(pan.CookProgress(), 1.0f), "case3 cooked progress full");

    FryingPan resume;
    Item earlyEgg = MakePiece(IngredientId::Egg);
    Check(resume.Put(earlyEgg) == FoodResult::Ok, "case4 early egg enters pan");
    resume.Update(1.0f);
    Item occupied = MakePiece(IngredientId::Rice);
    const Item occupiedBefore = occupied;
    Check(resume.Take(occupied) == FoodResult::ReceiverOccupied, "case4 full receiver rejected");
    Check(occupied == occupiedBefore, "case4 occupied receiver unchanged");
    Check(resume.Peek() != nullptr && Near(resume.Peek()->parts[0].heatSeconds, 1.0f),
        "case4 refused take keeps pan egg");
    Item earlyOut;
    Check(resume.Take(earlyOut) == FoodResult::Ok, "case4 raw egg can be taken early");
    Check(earlyOut.parts[0].cook == CookState::Raw && Near(earlyOut.parts[0].heatSeconds, 1.0f),
        "case4 early take preserves progress");
    Check(resume.IsEmpty(), "case4 successful take clears pan");
    Check(resume.Take(earlyOut) == FoodResult::SlotEmpty, "case4 empty pan rejects take");
    Check(resume.Put(earlyOut) == FoodResult::Ok, "case4 partly heated egg can resume");
    resume.Update(1.0f);
    Check(resume.Peek()->parts[0].cook == CookState::Cooked, "case4 resumed egg cooks");

    Item rejectedDish = MakePiece(IngredientId::Rice);
    const Item rejectedBefore = rejectedDish;
    Check(MakeFriedEggDish(rice, rejectedDish) == FoodResult::NotReadyToPlate,
        "case5 rice cannot become fried egg");
    Check(rejectedDish == rejectedBefore, "case5 failed conversion preserves output");
    Check(MakeFriedEggDish(egg, rejectedDish) == FoodResult::NotReadyToPlate,
        "case5 raw egg cannot plate");
    Check(rejectedDish == rejectedBefore, "case5 raw failure preserves output");
    Item fakeCooked = MakePiece(IngredientId::Egg);
    fakeCooked.parts[0].cook = CookState::Cooked;
    Check(MakeFriedEggDish(fakeCooked, rejectedDish) == FoodResult::NotReadyToPlate,
        "case5 abnormal cooked heat cannot plate");
    Check(rejectedDish == rejectedBefore, "case5 abnormal heat preserves output");
    Check(MakeFriedEggDish(Item{}, rejectedDish) == FoodResult::NoItemToPut,
        "case5 empty item cannot plate");
    Check(rejectedDish == rejectedBefore, "case5 empty failure preserves output");

    const Item cookedSource = *resume.Peek();
    Check(MakeFriedEggDish(cookedSource, rejectedDish) == FoodResult::Ok,
        "case5 cooked egg converts");
    Check(IsFriedEggDish(rejectedDish), "case5 converted item is fried egg");
    Check(IsReadyToPlate(rejectedDish), "case5 fried egg passes plating rule");
    Check(*resume.Peek() == cookedSource, "case5 conversion does not consume source");
    Check(FriedEggTag(rejectedDish) == 257, "case5 fried egg tag is 257");
    Check(TagDish(FriedEggTag(rejectedDish)) == DishId::FriedEgg, "case5 tag dish round trip");
    Check(TagCook(FriedEggTag(rejectedDish)) == CookState::Cooked, "case5 tag cook round trip");
    Check(FriedEggTag(Item{}) == kEmptyFoodTag, "case5 empty item tag zero");
    Check(FriedEggTag(rice) == kEmptyFoodTag, "case5 non dish tag zero");

    FryingPan burntPan;
    Check(burntPan.Put(egg) == FoodResult::Ok, "case6 egg added for burn test");
    burntPan.Update(6.0f);
    Check(burntPan.Peek()->parts[0].cook == CookState::Burnt, "case6 egg burnt at six seconds");
    Check(Near(burntPan.Peek()->parts[0].heatSeconds, 6.0f), "case6 heat clamped at six");
    Check(Near(burntPan.CookProgress(), 1.0f), "case6 burnt progress clamped");
    burntPan.Update(100.0f);
    Check(Near(burntPan.Peek()->parts[0].heatSeconds, 6.0f), "case6 burnt heat frozen");
    Item untouchedDish;
    Check(MakeFriedEggDish(*burntPan.Peek(), untouchedDish) == FoodResult::BurntFood,
        "case6 burnt egg cannot plate");
    Check(untouchedDish.IsEmpty(), "case6 burnt conversion produces nothing");
    Item burntOut;
    Check(burntPan.Take(burntOut) == FoodResult::Ok, "case6 burnt egg can be removed");
    Check(burntPan.IsEmpty(), "case6 burnt removal clears pan");

    TrashBin bin;
    Check(bin.Discard(burntOut) == FoodResult::Ok, "case7 burnt egg discarded");
    Check(burntOut.IsEmpty(), "case7 discard clears hand");
    Check(bin.Discard(burntOut) == FoodResult::NoItemToPut, "case7 empty hand discard rejected");
    Check(burntOut.IsEmpty(), "case7 empty discard produces nothing");
    Check(burntPan.Put(egg) == FoodResult::Ok, "case7 pan reusable after burnt removal");
    burntPan.Update(2.0f);
    Check(burntPan.Peek()->parts[0].cook == CookState::Cooked, "case7 new egg cooks normally");
    burntPan.Clear();
    Check(burntPan.IsEmpty(), "case7 clear empties pan");

    PlateSystem plates(2);
    PlatingStation station;
    FryingPan platePan;
    Item plateHand = MakePiece(IngredientId::Egg);
    platePan.Put(plateHand);
    plateHand = Item{};
    platePan.Update(2.0f);
    platePan.Take(plateHand);
    const Item cookedBefore = plateHand;
    Check(station.PlateFood(plateHand, plates) == PlatingResult::NoPlate,
        "case8 station without plate rejects");
    Check(plateHand == cookedBefore, "case8 no plate preserves cooked source");
    Check(station.PlacePlate(99, plates) == PlatingResult::PlateInvalid,
        "case8 invalid plate id rejected");
    Check(!station.HasPlate(), "case8 invalid placement leaves station empty");
    Check(station.PlacePlate(0, plates) == PlatingResult::Ok, "case8 clean plate placed");
    Check(station.HasPlate() && station.PlateOnStation() == 0,
        "case8 station records plate id");
    Check(station.PlacePlate(1, plates) == PlatingResult::StationOccupied,
        "case8 second plate rejected while occupied");
    Check(station.PlateOnStation() == 0, "case8 occupied station keeps first plate");

    Item rawHand = MakePiece(IngredientId::Egg);
    const Item rawBefore = rawHand;
    Check(station.PlateFood(rawHand, plates) == PlatingResult::NotReady,
        "case8 raw egg cannot plate");
    Check(rawHand == rawBefore, "case8 raw failure preserves source");
    Check(plates.state(0) == PlateState::Free && plates.itemCount(0) == 0,
        "case8 raw failure leaves plate free");
    Item burntHand = MakePiece(IngredientId::Egg);
    AdvanceHeat(burntHand.parts[0], 6.0f, true);
    const Item burntBefore = burntHand;
    Check(station.PlateFood(burntHand, plates) == PlatingResult::Burnt,
        "case8 burnt egg cannot plate");
    Check(burntHand == burntBefore, "case8 burnt failure preserves source");

    Check(station.PlateFood(plateHand, plates) == PlatingResult::Ok,
        "case8 cooked egg plates successfully");
    Check(plateHand.IsEmpty(), "case8 successful plating clears hand");
    Check(plates.itemCount(0) == 1 && plates.item(0, 0) == 257,
        "case8 plate records fried egg tag");
    Item secondHand = MakePiece(IngredientId::Egg);
    platePan.Put(secondHand);
    secondHand = Item{};
    platePan.Update(2.0f);
    platePan.Take(secondHand);
    const Item secondBefore = secondHand;
    Check(station.PlateFood(secondHand, plates) == PlatingResult::PlateNotFree,
        "case8 loaded plate rejects second egg");
    Check(secondHand == secondBefore, "case8 C rejection preserves cooked source");
    Check(plates.itemCount(0) == 1 && plates.item(0, 0) == 257,
        "case8 C rejection leaves plate unchanged");

    PlateId taken = kInvalidPlateId;
    Check(station.TakePlate(taken) == PlatingResult::Ok && taken == 0,
        "case8 loaded plate taken from station");
    Check(!station.HasPlate(), "case8 take clears station");
    Check(station.TakePlate(taken) == PlatingResult::NoPlate, "case8 empty station take rejected");
    Check(station.PlacePlate(1, plates) == PlatingResult::Ok, "case8 second clean plate placed");
    Check(station.PlateFood(secondHand, plates) == PlatingResult::Ok,
        "case8 retry on free plate succeeds");
    Check(secondHand.IsEmpty(), "case8 retry clears source");
    Check(plates.itemCount(1) == 1 && plates.item(1, 0) == 257,
        "case8 second plate records tag");
    Check(station.TakePlate(taken) == PlatingResult::Ok && taken == 1,
        "case8 second loaded plate taken");
    Check(station.PlacePlate(0, plates) == PlatingResult::PlateNotFree,
        "case8 loaded plate cannot return to station");
    Check(!station.HasPlate(), "case8 rejected placement keeps station empty");

    Item noPlateHand = MakePiece(IngredientId::Egg);
    AdvanceHeat(noPlateHand.parts[0], 2.0f, true);
    const Item noPlateBefore = noPlateHand;
    Check(station.PlateFood(noPlateHand, plates) == PlatingResult::NoPlate,
        "case8 empty station rejects cooked egg");
    Check(noPlateHand == noPlateBefore, "case8 empty station preserves cooked egg");
    station.Clear();
    Check(!station.HasPlate(), "case8 clear empties station");

    FryingPan left;
    FryingPan right;
    left.Put(egg);
    right.Put(egg);
    left.Update(2.0f);
    Check(left.Peek()->parts[0].cook == CookState::Cooked, "case9 left pan cooked");
    Check(right.Peek()->parts[0].cook == CookState::Raw, "case9 right pan unaffected");
    Check(Near(right.Peek()->parts[0].heatSeconds, 0.0f), "case9 independent heat clocks");

    if (g_fail == 0)
    {
        std::printf("SELFCHECK PASS\n");
        return true;
    }
    std::printf("SELFCHECK FAIL: %d case(s) failed\n", g_fail);
    return false;
}
}
