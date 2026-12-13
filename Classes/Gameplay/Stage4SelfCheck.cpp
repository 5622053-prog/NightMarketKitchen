#include "Gameplay/Stage4SelfCheck.h"

#include "Gameplay/BeefBox.h"
#include "Gameplay/CuttingBoard.h"
#include "Gameplay/DishRules.h"
#include "Gameplay/FoodRules.h"
#include "Gameplay/FriedEggDish.h"
#include "Gameplay/FryingPan.h"
#include "Gameplay/PlatingStation.h"
#include "Gameplay/RiceBin.h"

#include <cmath>
#include <iostream>
#include <limits>

namespace nmk
{
namespace
{
int g_fail = 0;

void Check(bool condition, const char* name)
{
    if (!condition)
    {
        std::cout << "FAIL " << name << "\n";
        ++g_fail;
    }
}

bool Near(float a, float b)
{
    return std::fabs(a - b) < 0.0001f;
}

Item MakeCutBeef()
{
    Item beef = MakePiece(IngredientId::Beef);
    beef.parts[0].cut = CutState::Cuted;
    return beef;
}

Item MakeCookedWok()
{
    FryingPan pan;
    pan.Put(MakePiece(IngredientId::Rice));
    pan.Put(MakeCutBeef());
    pan.Put(MakePiece(IngredientId::Egg));
    pan.Update(4.0f);
    Item out;
    pan.Take(out);
    return out;
}
}

// 跑一遍第四阶段五菜加工链路自检 全部通过返回 true
bool RunStage4SelfCheck()
{
    g_fail = 0;

    RiceBin riceBin;
    Item riceHand;
    Check(riceBin.Take(riceHand) == FoodResult::Ok, "case1 rice bin gives rice");
    Check(riceHand.kind == Item::Kind::Piece &&
              riceHand.count == 1 &&
              riceHand.parts[0].id == IngredientId::Rice &&
              riceHand.parts[0].cut == CutState::Whole &&
              riceHand.parts[0].cook == CookState::Raw,
        "case1 rice is a raw whole piece");
    Item occupiedHand = MakePiece(IngredientId::Egg);
    const Item occupiedBefore = occupiedHand;
    Check(riceBin.Take(occupiedHand) == FoodResult::ReceiverOccupied,
        "case1 rice bin rejects occupied hand");
    Check(occupiedHand == occupiedBefore, "case1 rice failure preserves hand");

    BeefBox beefBin;
    Item beefHand;
    Check(beefBin.Take(beefHand) == FoodResult::Ok, "case1 beef box gives beef");
    Check(beefHand.kind == Item::Kind::Piece &&
              beefHand.count == 1 &&
              beefHand.parts[0].id == IngredientId::Beef &&
              beefHand.parts[0].cut == CutState::Whole &&
              beefHand.parts[0].cook == CookState::Raw,
        "case1 beef is a raw whole piece");
    occupiedHand = MakePiece(IngredientId::Egg);
    Check(beefBin.Take(occupiedHand) == FoodResult::ReceiverOccupied,
        "case1 beef box rejects occupied hand");

    CuttingBoard board;
    Item emptyHand;
    Check(board.Put(emptyHand) == FoodResult::NoItemToPut, "case2 empty board put rejected");
    Item rice = MakePiece(IngredientId::Rice);
    Check(board.Put(rice) == FoodResult::InvalidFood, "case2 rice cannot be cut");
    Item cookedBeef = MakePiece(IngredientId::Beef);
    AdvanceHeat(cookedBeef.parts[0], 4.0f, true);
    Check(board.Put(cookedBeef) == FoodResult::InvalidFood, "case2 cooked beef cannot be cut");
    Item cutBeef = MakeCutBeef();
    Check(board.Put(cutBeef) == FoodResult::InvalidFood, "case2 already cut beef rejected");
    Check(board.IsEmpty(), "case2 invalid board puts leave board empty");

    Item beef = MakePiece(IngredientId::Beef);
    Check(board.Put(beef) == FoodResult::Ok, "case2 raw whole beef enters board");
    Check(board.Peek() != nullptr &&
              board.Peek()->parts[0].cut == CutState::Whole,
        "case2 board holds whole beef");
    Check(board.Put(beef) == FoodResult::SlotOccupied, "case2 occupied board rejects second beef");
    board.Update(1.0f, false);
    Check(Near(board.CutProgress(), 0.0f), "case2 released key pauses cutting");
    board.Update(1.0f, true);
    Check(Near(board.CutProgress(), 0.5f), "case2 one held second cuts half");
    Check(!board.IsCut(), "case2 half cut is not cut");
    board.Update(1.0f, false);
    Check(Near(board.CutProgress(), 0.5f), "case2 pause keeps cut progress");
    board.Update(1.0f, true);
    Check(board.IsCut(), "case2 two held seconds finish cut");
    Check(Near(board.CutProgress(), 1.0f), "case2 finished cut progress is one");

    Item cutOut;
    Check(board.Take(cutOut) == FoodResult::Ok, "case2 cut beef leaves board");
    Check(cutOut.parts[0].cut == CutState::Cuted, "case2 output beef is cut");
    Check(board.IsEmpty(), "case2 take empties board");
    Check(Near(board.CutProgress(), 0.0f), "case2 take resets cut progress");
    Check(board.Put(beef) == FoodResult::Ok, "case2 new beef enters board");
    Check(Near(board.CutProgress(), 0.0f), "case2 new beef starts at zero");
    board.Clear();
    Check(board.IsEmpty(), "case2 clear empties board");

    FryingPan pan;
    Check(pan.Count() == 0 && Near(pan.CookProgress(), 0.0f),
        "case3 empty wok has no progress");
    Check(!pan.AllCooked() && !pan.HasBurnt(), "case3 empty wok has no cooked or burnt");
    Check(pan.Put(MakePiece(IngredientId::Rice)) == FoodResult::Ok,
        "case3 rice enters empty wok");
    Check(pan.Count() == 1 && pan.Peek()->kind == Item::Kind::Piece,
        "case3 single ingredient stays piece");
    Check(pan.Put(MakePiece(IngredientId::Rice)) == FoodResult::DuplicateIngredient,
        "case3 duplicate rice rejected");
    Check(pan.Put(MakePiece(IngredientId::Beef)) == FoodResult::InvalidFood,
        "case3 uncut beef rejected by wok");
    Check(pan.Put(MakeCutBeef()) == FoodResult::Ok,
        "case3 cut beef enters wok");
    Check(pan.Count() == 2 && pan.Peek()->kind == Item::Kind::Piece,
        "case3 two ingredients stay a piece with two parts");
    Check(pan.Put(MakePiece(IngredientId::Egg)) == FoodResult::Ok,
        "case3 egg enters wok");
    Check(pan.Count() == 3, "case3 wok holds three ingredients");

    Item fourth = MakeCutBeef();
    const Item fourthBefore = fourth;
    Check(pan.Put(fourth) == FoodResult::WokFull, "case3 fourth ingredient rejected");
    Check(pan.Count() == 3 && fourth == fourthBefore, "case3 full wok preserves contents and hand");

    pan.Update(1.0f);
    Check(Near(pan.CookProgress(0), 1.0f / 3.0f), "case3 rice progress after one second");
    Check(Near(pan.CookProgress(1), 0.25f), "case3 beef progress after one second");
    Check(Near(pan.CookProgress(2), 0.5f), "case3 egg progress after one second");
    Check(Near(pan.CookProgress(), 0.25f), "case3 whole wok progress is slowest part");
    pan.Update(2.0f);
    Check(!pan.AllCooked(), "case3 wok not all cooked after three seconds");
    Check(!pan.HasBurnt(), "case3 wok not burnt after three seconds");
    pan.Update(1.0f);
    Check(pan.AllCooked(), "case3 all ingredients cooked after four seconds");
    Check(!pan.HasBurnt(), "case3 cooked wok is not burnt");
    Check(Near(pan.CookProgress(), 1.0f), "case3 cooked wok progress is one");

    Item wokOut;
    Check(pan.Take(wokOut) == FoodResult::Ok, "case3 cooked wok contents can be taken");
    Check(wokOut.kind == Item::Kind::Piece && wokOut.count == 3,
        "case3 taken contents keep three ingredients");
    Check(pan.IsEmpty(), "case3 take empties wok");

    // 半熟三料组合取出后必须能整体回锅继续加热
    FryingPan partialPan;
    partialPan.Put(MakePiece(IngredientId::Rice));
    partialPan.Put(MakeCutBeef());
    partialPan.Put(MakePiece(IngredientId::Egg));
    partialPan.Update(1.0f);
    Item partialOut;
    Check(partialPan.Take(partialOut) == FoodResult::Ok,
        "case3b half cooked combo can leave wok");
    Check(partialOut.count == 3 &&
              partialOut.parts[0].cook == CookState::Raw &&
              partialOut.parts[1].cook == CookState::Raw &&
              partialOut.parts[2].cook == CookState::Raw,
        "case3b taken combo really contains three raw parts");
    FryingPan resumePan;
    Check(resumePan.Put(partialOut) == FoodResult::Ok,
        "case3b half cooked combo re-enters empty wok");
    Check(resumePan.Count() == 3 &&
              Near(resumePan.CookProgress(0), 1.0f / 3.0f) &&
              Near(resumePan.CookProgress(1), 0.25f),
        "case3b resumed combo keeps per part progress");
    resumePan.Update(0.0f);
    Check(Near(resumePan.CookProgress(0), 1.0f / 3.0f),
        "case3b zero dt keeps resumed progress");
    resumePan.Update(3.0f);
    Check(resumePan.AllCooked() && !resumePan.HasBurnt(),
        "case3b resumed combo finishes cooking");

    // 组合内部有重复原料时整体拒绝
    Item duplicateCombo;
    duplicateCombo.kind = Item::Kind::Piece;
    duplicateCombo.count = 2;
    duplicateCombo.parts[0] = MakePiece(IngredientId::Rice).parts[0];
    duplicateCombo.parts[1] = duplicateCombo.parts[0];
    FryingPan dupComboPan;
    const Item duplicateComboBefore = duplicateCombo;
    Check(dupComboPan.Put(duplicateCombo) == FoodResult::DuplicateIngredient,
        "case3b combo with internal duplicate rejected");
    Check(dupComboPan.IsEmpty() && duplicateCombo == duplicateComboBefore,
        "case3b duplicate combo rejection preserves pan and hand");

    // 真实制出鸡蛋先熟而米饭仍生的组合 再整体取出回锅续热
    FryingPan mixedSourcePan;
    Check(mixedSourcePan.Put(MakePiece(IngredientId::Rice)) == FoodResult::Ok &&
              mixedSourcePan.Put(MakePiece(IngredientId::Egg)) == FoodResult::Ok,
        "case3b rice and egg enter source wok");
    mixedSourcePan.Update(2.0f);
    Item mixedCombo;
    Check(mixedSourcePan.Take(mixedCombo) == FoodResult::Ok,
        "case3b mixed raw and cooked combo leaves source wok");
    Check(mixedCombo.count == 2 &&
              mixedCombo.parts[0].cook == CookState::Raw &&
              mixedCombo.parts[1].cook == CookState::Cooked &&
              Near(mixedCombo.parts[0].heatSeconds, 2.0f) &&
              Near(mixedCombo.parts[1].heatSeconds, 2.0f),
        "case3b taken combo really has raw rice and cooked egg");
    FryingPan mixedComboPan;
    Check(mixedComboPan.Put(mixedCombo) == FoodResult::Ok,
        "case3b unfinished combo with cooked part can reenter wok");
    Check(mixedComboPan.Count() == 2 &&
              Near(mixedComboPan.CookProgress(0), 2.0f / 3.0f) &&
              Near(mixedComboPan.CookProgress(1), 1.0f),
        "case3b mixed combo keeps rice and egg progress");
    mixedComboPan.Update(1.0f);
    Check(mixedComboPan.AllCooked() && !mixedComboPan.HasBurnt(),
        "case3b mixed combo finishes without resetting cooked egg");

    // 全部已经成熟的多件组合不再回锅 和单份熟蛋规则一致
    Item finishedCombo;
    finishedCombo.kind = Item::Kind::Piece;
    finishedCombo.count = 2;
    finishedCombo.parts[0] = MakePiece(IngredientId::Rice).parts[0];
    finishedCombo.parts[1] = MakePiece(IngredientId::Egg).parts[0];
    AdvanceHeat(finishedCombo.parts[0], 3.0f, true);
    AdvanceHeat(finishedCombo.parts[1], 2.0f, true);
    FryingPan finishedComboPan;
    const Item finishedComboBefore = finishedCombo;
    Check(finishedComboPan.Put(finishedCombo) == FoodResult::InvalidFood,
        "case3b fully cooked combo cannot reenter wok");
    Check(finishedComboPan.IsEmpty() && finishedCombo == finishedComboBefore,
        "case3b fully cooked rejection preserves pan and hand");

    // 空锅放整组 米饭加鸡蛋 再与锅里的牛肉合并成三料
    Item riceEggCombo;
    riceEggCombo.kind = Item::Kind::Piece;
    riceEggCombo.count = 2;
    riceEggCombo.parts[0] = MakePiece(IngredientId::Rice).parts[0];
    riceEggCombo.parts[1] = MakePiece(IngredientId::Egg).parts[0];
    FryingPan mergePan;
    Check(mergePan.Put(MakeCutBeef()) == FoodResult::Ok,
        "case3b beef enters wok first");
    Check(mergePan.Put(riceEggCombo) == FoodResult::Ok,
        "case3b rice egg combo merges into occupied wok");
    Check(mergePan.Count() == 3, "case3b merged wok holds three parts");
    mergePan.Update(4.0f);
    Check(mergePan.AllCooked(), "case3b merged combo cooks fully");

    // 组合与锅内原料重复时拒绝
    FryingPan clashPan;
    clashPan.Put(MakeCutBeef());
    Item beefRiceCombo;
    beefRiceCombo.kind = Item::Kind::Piece;
    beefRiceCombo.count = 2;
    beefRiceCombo.parts[0] = MakePiece(IngredientId::Beef).parts[0];
    beefRiceCombo.parts[0].cut = CutState::Cuted;
    beefRiceCombo.parts[1] = MakePiece(IngredientId::Rice).parts[0];
    const Item clashBefore = beefRiceCombo;
    Check(clashPan.Put(beefRiceCombo) == FoodResult::DuplicateIngredient,
        "case3b combo clashes with existing beef");
    Check(clashPan.Count() == 1 && beefRiceCombo == clashBefore,
        "case3b clash rejection preserves pan and hand");

    FryingPan burntPan;
    burntPan.Put(MakePiece(IngredientId::Egg));
    burntPan.Update(6.0f);
    Check(burntPan.HasBurnt(), "case4 egg burns at six seconds");
    Check(!burntPan.AllCooked(), "case4 burnt wok is not all cooked");
    Item addToBurnt = MakePiece(IngredientId::Rice);
    const Item addBefore = addToBurnt;
    Check(burntPan.Put(addToBurnt) == FoodResult::BurntFood,
        "case4 new ingredient rejected by burnt wok");
    Check(addToBurnt == addBefore, "case4 burnt rejection preserves hand");
    burntPan.Clear();
    Check(burntPan.IsEmpty(), "case4 burnt wok can be cleared");

    FryingPan eggPan;
    eggPan.Put(MakePiece(IngredientId::Egg));
    eggPan.Update(2.0f);
    Item eggOut;
    Check(eggPan.Take(eggOut) == FoodResult::Ok, "case5 fried egg can leave wok");
    Check(eggOut.kind == Item::Kind::Piece, "case5 single egg keeps piece shape");
    Item friedEgg;
    Check(MakeFriedEggDish(eggOut, friedEgg) == FoodResult::Ok,
        "case5 stage3 fried egg conversion still works");
    Check(FriedEggTag(friedEgg) == 257, "case5 fried egg tag remains 257");

    Item cookedEgg = MakePiece(IngredientId::Egg);
    AdvanceHeat(cookedEgg.parts[0], 2.0f, true);
    Item dish;
    Check(MakeCookedDish(cookedEgg, DishId::FriedEgg, dish) == FoodResult::Ok,
        "case6 cooked piece becomes dish");
    Check(DishTag(dish) == MakeTag(DishId::FriedEgg, CookState::Cooked),
        "case6 single dish tag is correct");
    Item multiDish;
    Check(MakeCookedDish(wokOut, DishId::BeefEggFriedRice, multiDish) == FoodResult::Ok,
        "case6 cooked wok becomes multi ingredient dish");
    Check(multiDish.kind == Item::Kind::Dish && multiDish.count == 3,
        "case6 multi dish keeps ingredient count");
    Check(DishTag(multiDish) == MakeTag(DishId::BeefEggFriedRice, CookState::Cooked),
        "case6 multi dish tag is correct");
    Item rawWok = MakePiece(IngredientId::Rice);
    Item unchanged = dish;
    Check(MakeCookedDish(rawWok, DishId::FriedRice, unchanged) == FoodResult::NotReadyToPlate,
        "case6 raw wok cannot become dish");
    Check(unchanged == dish, "case6 failed dish conversion preserves output");
    Item burntWok = MakePiece(IngredientId::Egg);
    AdvanceHeat(burntWok.parts[0], 6.0f, true);
    Check(MakeCookedDish(burntWok, DishId::FriedEgg, unchanged) == FoodResult::BurntFood,
        "case6 burnt wok cannot become dish");
    Item mixedWok;
    mixedWok.kind = Item::Kind::Piece;
    mixedWok.count = 2;
    mixedWok.parts[0] = MakePiece(IngredientId::Rice).parts[0];
    mixedWok.parts[1] = burntWok.parts[0];
    Check(MakeCookedDish(mixedWok, DishId::EggFriedRice, unchanged) == FoodResult::BurntFood,
        "case6 burnt ingredient has priority over raw ingredient");
    Check(MakeCookedDish(cookedEgg, DishId::None, unchanged) == FoodResult::InvalidFood,
        "case6 invalid dish id rejected");
    Check(DishTag(rawWok) == kEmptyFoodTag, "case6 raw item has no dish tag");

    PlateSystem plates(2);
    PlatingStation station;
    Item plateHand = MakeCookedWok();
    const Item plateBefore = plateHand;
    Check(station.PlateDish(plateHand, DishId::BeefEggFriedRice, plates) == PlatingResult::NoPlate,
        "case7 dish without plate rejected");
    Check(plateHand == plateBefore, "case7 no plate preserves dish source");
    Check(station.PlacePlate(0, plates) == PlatingResult::Ok, "case7 clean plate placed");
    Item rawHand = MakePiece(IngredientId::Egg);
    Check(station.PlateDish(rawHand, DishId::FriedEgg, plates) == PlatingResult::NotReady,
        "case7 raw hand cannot plate dish");
    Item burntHand = MakePiece(IngredientId::Egg);
    AdvanceHeat(burntHand.parts[0], 6.0f, true);
    Check(station.PlateDish(burntHand, DishId::FriedEgg, plates) == PlatingResult::Burnt,
        "case7 burnt hand cannot plate dish");
    Check(station.PlateDish(plateHand, DishId::BeefEggFriedRice, plates) == PlatingResult::Ok,
        "case7 cooked dish plates successfully");
    Check(plateHand.IsEmpty(), "case7 successful dish plating clears hand");
    Check(plates.itemCount(0) == 1 &&
              plates.item(0, 0) == MakeTag(DishId::BeefEggFriedRice, CookState::Cooked),
        "case7 plate records dish tag");

    Item secondDish = MakeCookedWok();
    const Item secondBefore = secondDish;
    Check(station.PlateDish(secondDish, DishId::BeefEggFriedRice, plates) ==
              PlatingResult::PlateNotFree,
        "case7 loaded plate rejects second dish");
    Check(secondDish == secondBefore, "case7 C rejection preserves dish source");
    PlateId taken = kInvalidPlateId;
    Check(station.TakePlate(taken) == PlatingResult::Ok && taken == 0,
        "case7 loaded dish plate taken");
    Check(station.PlacePlate(1, plates) == PlatingResult::Ok, "case7 second clean plate placed");
    Check(station.PlateDish(secondDish, DishId::BeefEggFriedRice, plates) == PlatingResult::Ok,
        "case7 dish retry succeeds");
    Check(secondDish.IsEmpty(), "case7 retry clears dish source");

    return g_fail == 0;
}
}
