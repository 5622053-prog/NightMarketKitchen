#include "Gameplay/Stage5SelfCheck.h"

#include "Gameplay/CuttingBoard.h"
#include "Gameplay/DishRules.h"
#include "Gameplay/FoodRules.h"
#include "Gameplay/FryingPan.h"
#include "Gameplay/GrillStation.h"
#include "Gameplay/MushroomBox.h"
#include "Gameplay/PepperBox.h"
#include "Gameplay/PlatingStation.h"
#include "Gameplay/TrashBin.h"

#include <cmath>
#include <iostream>

namespace nmk
{
namespace
{
int g_fail = 0;
int g_checks = 0;

void Check(bool condition, const char* name)
{
    ++g_checks;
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

Item MakeCutPiece(IngredientId id)
{
    Item item = MakePiece(id);
    item.parts[0].cut = CutState::Cuted;
    return item;
}

Item MakeCookedOnGrill(const Item& first, const Item& second, float seconds)
{
    GrillStation grill;
    grill.Put(first);
    if (!second.IsEmpty())
    {
        grill.Put(second);
    }
    grill.Update(seconds);
    Item out;
    grill.Take(out);
    return out;
}
}

// 跑一遍第五阶段烤位、切配和四道菜加工链路自检 全部通过返回 true
bool RunStage5SelfCheck()
{
    g_fail = 0;
    g_checks = 0;

    // ---- 1. 青椒箱和香菇箱 ----
    PepperBox pepperBox;
    Item pepper;
    Check(pepperBox.Take(pepper) == FoodResult::Ok, "case1 pepper box gives pepper");
    Check(pepper.kind == Item::Kind::Piece &&
              pepper.count == 1 &&
              pepper.parts[0].id == IngredientId::Pepper &&
              pepper.parts[0].cut == CutState::Whole &&
              pepper.parts[0].cook == CookState::Raw,
        "case1 pepper is raw and whole");

    Item occupiedHand = MakePiece(IngredientId::Egg);
    const Item occupiedBefore = occupiedHand;
    Check(pepperBox.Take(occupiedHand) == FoodResult::ReceiverOccupied,
        "case1 pepper box rejects occupied hand");
    Check(occupiedHand == occupiedBefore, "case1 pepper failure preserves hand");

    MushroomBox mushroomBox;
    Item mushroom;
    Check(mushroomBox.Take(mushroom) == FoodResult::Ok, "case1 mushroom box gives mushroom");
    Check(mushroom.kind == Item::Kind::Piece &&
              mushroom.count == 1 &&
              mushroom.parts[0].id == IngredientId::Mushroom &&
              mushroom.parts[0].cut == CutState::Whole &&
              mushroom.parts[0].cook == CookState::Raw,
        "case1 mushroom is raw and whole");

    occupiedHand = MakePiece(IngredientId::Egg);
    Check(mushroomBox.Take(occupiedHand) == FoodResult::ReceiverOccupied,
        "case1 mushroom box rejects occupied hand");
    Check(occupiedHand.parts[0].id == IngredientId::Egg,
        "case1 mushroom failure preserves hand");

    // ---- 2. 青椒免切 香菇和牛肉先切 ----
    CuttingBoard board;
    Item rawPepper = MakePiece(IngredientId::Pepper);
    const Item rawPepperBefore = rawPepper;
    Check(board.Put(rawPepper) == FoodResult::InvalidFood,
        "case2 pepper does not need the cutting board");
    Check(board.IsEmpty(), "case2 rejected pepper leaves board empty");
    Check(rawPepper == rawPepperBefore, "case2 rejected pepper preserves hand");

    Item rawMushroom = MakePiece(IngredientId::Mushroom);
    Check(board.Put(rawMushroom) == FoodResult::Ok,
        "case2 whole raw mushroom enters board");
    board.Update(1.0f, false);
    Check(Near(board.CutProgress(), 0.0f),
        "case2 releasing the key pauses mushroom cutting");
    board.Update(1.0f, true);
    Check(Near(board.CutProgress(), 0.5f),
        "case2 mushroom cutting advances while held");
    board.Update(1.0f, true);
    Check(board.IsCut() && Near(board.CutProgress(), 1.0f),
        "case2 mushroom is cut after two seconds");

    Item cutMushroom;
    Check(board.Take(cutMushroom) == FoodResult::Ok,
        "case2 cut mushroom leaves board");
    Check(cutMushroom.parts[0].cut == CutState::Cuted,
        "case2 taken mushroom stays cut");
    Check(board.IsEmpty() && Near(board.CutProgress(), 0.0f),
        "case2 taking mushroom resets board progress");

    Item rawBeef = MakePiece(IngredientId::Beef);
    Check(board.Put(rawBeef) == FoodResult::Ok,
        "case2 beef still enters the board");
    board.Update(2.0f, true);
    Item cutBeef;
    Check(board.Take(cutBeef) == FoodResult::Ok &&
              cutBeef.parts[0].cut == CutState::Cuted,
        "case2 beef cutting regression passes");

    Item cookedMushroom = MakeCutPiece(IngredientId::Mushroom);
    AdvanceHeat(cookedMushroom.parts[0], 3.0f, true);
    const Item cookedMushroomBefore = cookedMushroom;
    Check(board.Put(cookedMushroom) == FoodResult::InvalidFood,
        "case2 cooked mushroom cannot be cut again");
    Check(cookedMushroom == cookedMushroomBefore,
        "case2 rejected cooked mushroom preserves hand");

    // ---- 3. 烤位原料和切配校验 ----
    GrillStation grill;
    Item wholeMushroom = MakePiece(IngredientId::Mushroom);
    const Item wholeMushroomBefore = wholeMushroom;
    Check(grill.Put(wholeMushroom) == FoodResult::InvalidFood,
        "case3 whole mushroom is refused by grill");
    Check(grill.IsEmpty(), "case3 refused mushroom leaves grill empty");
    Check(wholeMushroom == wholeMushroomBefore,
        "case3 refused mushroom preserves hand");

    Item wholeBeef = MakePiece(IngredientId::Beef);
    Check(grill.Put(wholeBeef) == FoodResult::InvalidFood,
        "case3 whole beef is refused by grill");

    Item rice = MakePiece(IngredientId::Rice);
    Check(grill.Put(rice) == FoodResult::InvalidFood,
        "case3 rice is not a grill ingredient");

    Check(grill.Put(pepper) == FoodResult::Ok, "case3 pepper enters grill");
    Check(grill.Count() == 1, "case3 grill holds one pepper");
    const Item duplicatePepper = MakePiece(IngredientId::Pepper);
    Check(grill.Put(duplicatePepper) == FoodResult::DuplicateIngredient,
        "case3 duplicate pepper is refused");
    Check(grill.Count() == 1, "case3 duplicate leaves grill unchanged");
    grill.Clear();

    Item rawPair;
    rawPair.kind = Item::Kind::Piece;
    rawPair.count = 2;
    rawPair.parts[0] = pepper.parts[0];
    rawPair.parts[1] = cutBeef.parts[0];
    Check(grill.Put(rawPair) == FoodResult::Ok,
        "case3 two raw ingredients can enter together");
    Check(grill.Count() == 2, "case3 atomic pair fills the grill");
    grill.Clear();

    Item duplicatePair;
    duplicatePair.kind = Item::Kind::Piece;
    duplicatePair.count = 2;
    duplicatePair.parts[0] = pepper.parts[0];
    duplicatePair.parts[1] = pepper.parts[0];
    Check(grill.Put(duplicatePair) == FoodResult::DuplicateIngredient,
        "case3 duplicate inside a pair is refused");
    Check(grill.IsEmpty(), "case3 refused pair leaves grill empty");

    // ---- 4. 单件烤青椒 ----
    Check(grill.Put(pepper) == FoodResult::Ok, "case4 pepper enters grill");
    grill.Update(1.5f);
    Check(!grill.AllCooked() && Near(grill.CookProgress(), 0.5f),
        "case4 pepper is half cooked");
    grill.Update(1.5f);
    Check(grill.AllCooked() && !grill.HasBurnt(),
        "case4 pepper is cooked and not burnt");
    Item cookedPepper;
    Check(grill.Take(cookedPepper) == FoodResult::Ok &&
              cookedPepper.count == 1 &&
              cookedPepper.parts[0].cook == CookState::Cooked,
        "case4 cooked pepper leaves grill");
    Item pepperDish;
    Check(MakeCookedDish(cookedPepper, DishId::GrilledPepper, pepperDish) == FoodResult::Ok &&
              pepperDish.kind == Item::Kind::Dish &&
              pepperDish.dish == DishId::GrilledPepper,
        "case4 pepper becomes grilled pepper dish");
    Check(DishTag(pepperDish) == 1537, "case4 grilled pepper tag is 1537");

    // ---- 5. 单件烤香菇 ----
    Check(grill.Put(cutMushroom) == FoodResult::Ok,
        "case5 cut mushroom enters grill");
    grill.Update(3.0f);
    Check(grill.AllCooked(), "case5 mushroom is cooked");
    Item cookedMushroomOnGrill;
    Check(grill.Take(cookedMushroomOnGrill) == FoodResult::Ok,
        "case5 cooked mushroom leaves grill");
    Item mushroomDish;
    Check(MakeCookedDish(cookedMushroomOnGrill, DishId::GrilledMushroom, mushroomDish) ==
              FoodResult::Ok &&
              mushroomDish.dish == DishId::GrilledMushroom,
        "case5 mushroom becomes grilled mushroom dish");
    Check(DishTag(mushroomDish) == 2305, "case5 grilled mushroom tag is 2305");

    // ---- 6. 青椒牛肉拼盘 ----
    Check(grill.Put(pepper) == FoodResult::Ok, "case6 pepper enters combo grill");
    Check(grill.Put(cutBeef) == FoodResult::Ok, "case6 beef enters same grill");
    Check(grill.Count() == 2, "case6 combo has two ingredients");
    grill.Update(4.0f);
    Check(grill.AllCooked() && !grill.HasBurnt(),
        "case6 pepper and beef are both cooked");
    Item pepperBeef;
    Check(grill.Take(pepperBeef) == FoodResult::Ok && pepperBeef.count == 2,
        "case6 combo leaves grill as two pieces");
    Item pepperBeefDish;
    Check(MakeCookedDish(pepperBeef, DishId::PepperBeefSkewer, pepperBeefDish) ==
              FoodResult::Ok &&
              pepperBeefDish.count == 2 &&
              pepperBeefDish.dish == DishId::PepperBeefSkewer,
        "case6 combo becomes pepper beef dish");
    Check(DishTag(pepperBeefDish) == 1793, "case6 pepper beef tag is 1793");

    // ---- 7. 香菇牛肉拼盘 ----
    Check(grill.Put(cutMushroom) == FoodResult::Ok,
        "case7 mushroom enters combo grill");
    Check(grill.Put(cutBeef) == FoodResult::Ok, "case7 beef enters same grill");
    grill.Update(4.0f);
    Check(grill.AllCooked(), "case7 mushroom and beef are both cooked");
    Item mushroomBeef;
    Check(grill.Take(mushroomBeef) == FoodResult::Ok && mushroomBeef.count == 2,
        "case7 combo leaves grill as two pieces");
    Item mushroomBeefDish;
    Check(MakeCookedDish(mushroomBeef, DishId::MushroomBeefSkewer, mushroomBeefDish) ==
              FoodResult::Ok &&
              mushroomBeefDish.dish == DishId::MushroomBeefSkewer,
        "case7 combo becomes mushroom beef dish");
    Check(DishTag(mushroomBeefDish) == 2049, "case7 mushroom beef tag is 2049");

    // ---- 8. 两个烤位独立计时 暂停时不推进 ----
    GrillStation leftGrill;
    GrillStation rightGrill;
    Check(leftGrill.Put(pepper) == FoodResult::Ok &&
              rightGrill.Put(pepper) == FoodResult::Ok,
        "case8 both grills accept pepper");
    leftGrill.Update(1.0f);
    Check(leftGrill.CookProgress() > 0.0f &&
              Near(rightGrill.CookProgress(), 0.0f),
        "case8 grills advance independently");
    const float leftHeat = leftGrill.Peek()->parts[0].heatSeconds;
    const float rightHeat = rightGrill.Peek()->parts[0].heatSeconds;
    Check(Near(leftHeat, 1.0f) && Near(rightHeat, 0.0f),
        "case8 paused grill keeps its own heat");
    rightGrill.Update(2.0f);
    Check(Near(leftGrill.Peek()->parts[0].heatSeconds, 1.0f) &&
              Near(rightGrill.Peek()->parts[0].heatSeconds, 2.0f),
        "case8 updating one grill does not advance the other");

    // ---- 9. 满炉和失败原子性 ----
    leftGrill.Clear();
    Check(leftGrill.Put(pepper) == FoodResult::Ok, "case9 first grill item accepted");
    Check(leftGrill.Put(cutBeef) == FoodResult::Ok, "case9 second grill item accepted");
    Item extraMushroom = MakeCutPiece(IngredientId::Mushroom);
    const Item extraMushroomBefore = extraMushroom;
    Check(leftGrill.Put(extraMushroom) == FoodResult::WokFull,
        "case9 third ingredient is refused");
    Check(leftGrill.Count() == 2, "case9 full grill keeps two items");
    Check(extraMushroom == extraMushroomBefore, "case9 full grill preserves hand");

    // ---- 9b. GameScene 复用的加热位对象切换到烤位模式 ----
    FryingPan grillPan;
    grillPan.SetGrillMode(true);
    Check(grillPan.IsGrillMode(), "case9b heater switches to grill mode");
    Check(grillPan.Put(pepper) == FoodResult::Ok,
        "case9b grill mode accepts pepper");
    Check(grillPan.Put(cutBeef) == FoodResult::Ok,
        "case9b grill mode accepts cut beef");
    Item thirdOnPan = MakeCutPiece(IngredientId::Mushroom);
    Check(grillPan.Put(thirdOnPan) == FoodResult::WokFull,
        "case9b grill mode stops at two items");
    grillPan.Update(4.0f);
    Check(grillPan.AllCooked(), "case9b grill mode cooks both items");
    Item panOutput;
    Check(grillPan.Take(panOutput) == FoodResult::Ok && panOutput.count == 2,
        "case9b grill mode takes both items");
    grillPan.SetGrillMode(false);
    Check(!grillPan.IsGrillMode() && grillPan.IsEmpty(),
        "case9b leaving grill mode clears contents");
    Check(grillPan.Put(MakePiece(IngredientId::Rice)) == FoodResult::Ok,
        "case9b wok mode still accepts rice");
    grillPan.SetGrillMode(true);
    Check(grillPan.IsEmpty(), "case9b switching back clears wok contents");

    // ---- 10. 烧焦 清焦和失败保留 ----
    GrillStation burntGrill;
    Check(burntGrill.Put(pepper) == FoodResult::Ok, "case10 pepper enters grill");
    burntGrill.Update(7.0f);
    Check(burntGrill.HasBurnt() && !burntGrill.AllCooked(),
        "case10 pepper is burnt at seven seconds");
    Item lateBeef = MakeCutPiece(IngredientId::Beef);
    const Item lateBeefBefore = lateBeef;
    Check(burntGrill.Put(lateBeef) == FoodResult::BurntFood,
        "case10 burnt grill refuses new food");
    Check(burntGrill.Count() == 1 && lateBeef == lateBeefBefore,
        "case10 burnt failure preserves grill and hand");
    Item burntHand;
    Check(burntGrill.Take(burntHand) == FoodResult::Ok &&
              burntHand.parts[0].cook == CookState::Burnt,
        "case10 burnt food can be taken out");
    TrashBin trash;
    Check(trash.Discard(burntHand) == FoodResult::Ok && burntHand.IsEmpty(),
        "case10 burnt food can be discarded");
    burntGrill.Clear();
    Check(burntGrill.IsEmpty(), "case10 cleared grill is reusable");

    // ---- 11. 半熟组合取出再放回 ----
    GrillStation reentryGrill;
    Check(reentryGrill.Put(pepper) == FoodResult::Ok &&
              reentryGrill.Put(cutBeef) == FoodResult::Ok,
        "case11 combo starts on grill");
    reentryGrill.Update(3.5f);
    Item halfCombo;
    Check(reentryGrill.Take(halfCombo) == FoodResult::Ok &&
              halfCombo.count == 2,
        "case11 half-cooked combo can be taken");
    Check(halfCombo.parts[0].cook == CookState::Cooked &&
              halfCombo.parts[1].cook == CookState::Raw,
        "case11 combo keeps one cooked and one raw part");
    Check(reentryGrill.Put(halfCombo) == FoodResult::Ok,
        "case11 mixed combo can return to an empty grill");
    reentryGrill.Update(0.5f);
    Check(reentryGrill.AllCooked(), "case11 returned combo finishes cooking");
    Item finishedCombo;
    Check(reentryGrill.Take(finishedCombo) == FoodResult::Ok,
        "case11 finished combo leaves grill");
    const Item finishedBefore = finishedCombo;
    Check(reentryGrill.Put(finishedCombo) == FoodResult::InvalidFood,
        "case11 fully cooked combo cannot return");
    Check(finishedCombo == finishedBefore,
        "case11 refused finished combo preserves hand");

    // ---- 12. 取物失败保留 ----
    GrillStation takeGrill;
    Check(takeGrill.Put(pepper) == FoodResult::Ok, "case12 grill has pepper");
    Item occupiedReceiver = MakePiece(IngredientId::Egg);
    const Item occupiedReceiverBefore = occupiedReceiver;
    Check(takeGrill.Take(occupiedReceiver) == FoodResult::ReceiverOccupied,
        "case12 occupied hand refuses grill take");
    Check(takeGrill.Count() == 1 && occupiedReceiver == occupiedReceiverBefore,
        "case12 failed take preserves grill and hand");

    // ---- 13. 四道菜装盘和标签 ----
    PlateSystem plates(1);
    PlatingStation station;
    Check(station.PlacePlate(0, plates) == PlatingResult::Ok,
        "case13 clean plate placed");
    Item servingCombo = MakeCookedOnGrill(pepper, cutBeef, 4.0f);
    Check(station.PlateDish(servingCombo, DishId::PepperBeefSkewer, plates) ==
              PlatingResult::Ok,
        "case13 pepper beef combo plates");
    Check(servingCombo.IsEmpty(), "case13 successful plating clears hand");
    Check(plates.itemCount(0) == 1 &&
              plates.item(0, 0) == MakeTag(DishId::PepperBeefSkewer, CookState::Cooked),
        "case13 plate records pepper beef tag");

    Check(MakeTag(DishId::FriedEgg, CookState::Cooked) == 257,
        "case13 stage-3 fried egg tag is still 257");
    Check(MakeTag(DishId::GrilledPepper, CookState::Cooked) == 1537,
        "case13 grilled pepper id is stable");
    Check(MakeTag(DishId::GrilledMushroom, CookState::Cooked) == 2305,
        "case13 grilled mushroom id is stable");
    Check(MakeTag(DishId::PepperBeefSkewer, CookState::Cooked) == 1793,
        "case13 pepper beef id is stable");
    Check(MakeTag(DishId::MushroomBeefSkewer, CookState::Cooked) == 2049,
        "case13 mushroom beef id is stable");

    // ---- 14. 未熟不能成菜 失败不覆盖输出 ----
    Item rawCombo = MakePiece(IngredientId::Pepper);
    Item unchanged;
    unchanged.kind = Item::Kind::Piece;
    unchanged.count = 1;
    unchanged.parts[0].id = IngredientId::Rice;
    const Item unchangedBefore = unchanged;
    Check(MakeCookedDish(rawCombo, DishId::GrilledPepper, unchanged) ==
              FoodResult::NotReadyToPlate,
        "case14 raw food cannot become dish");
    Check(unchanged == unchangedBefore,
        "case14 failed conversion preserves output");

    std::cout << "[stage5] " << g_checks << " checks, " << g_fail << " failed\n";
    return g_fail == 0;
}
}
