#include "Gameplay/Stage6SelfCheck.h"

#include "Gameplay/DishRules.h"
#include "Gameplay/FoodRules.h"
#include "Gameplay/FryingPan.h"
#include "Gameplay/PlatingStation.h"
#include "Plates/PlateSystem.h"

#include <iostream>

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

Item MakeCookedEgg()
{
    Item egg = MakePiece(IngredientId::Egg);
    egg.parts[0].cook = CookState::Cooked;
    egg.parts[0].heatSeconds = RuleOf(IngredientId::Egg).cookSeconds;
    return egg;
}
}

// 验证装盘成功才清空源物品；生食、脏盘、已装菜盘失败时双方都保留。
bool RunStage6SelfCheck()
{
    g_fail = 0;

    // Item 的字段比较和运算符重载是 B 演示“原物是否被改动”的依据。
    Item original = MakePiece(IngredientId::Egg);
    Item same = original;
    Check(original == same, "case1 equal items compare equal");
    same.parts[0].heatSeconds += 1.0f;
    Check(original != same, "case1 any field difference compares unequal");
    Check(original == MakePiece(IngredientId::Egg), "case1 original fields stay unchanged");

    // 生食不能装盘：源食材保留，净盘仍是 Free 且没有装菜。
    PlateSystem rawPlates(1);
    PlatingStation rawStation;
    Check(rawStation.PlacePlate(0, rawPlates) == PlatingResult::Ok,
        "case2 clean plate placed for raw test");
    Item raw = MakePiece(IngredientId::Egg);
    const Item rawBefore = raw;
    Check(rawStation.PlateDish(raw, DishId::FriedEgg, rawPlates) == PlatingResult::NotReady,
        "case2 raw food is rejected");
    Check(raw == rawBefore, "case2 raw rejection preserves source");
    Check(rawPlates.state(0) == PlateState::Free && rawPlates.itemCount(0) == 0,
        "case2 raw rejection leaves plate free and empty");

    // 已装菜的盘拒绝第二份：第二份保留，盘中第一份和盘状态不变。
    PlateSystem loadedPlates(1);
    PlatingStation loadedStation;
    Check(loadedStation.PlacePlate(0, loadedPlates) == PlatingResult::Ok,
        "case3 clean plate placed for loaded test");
    Item first = MakeCookedEgg();
    Check(loadedStation.PlateDish(first, DishId::FriedEgg, loadedPlates) == PlatingResult::Ok,
        "case3 first cooked dish plates successfully");
    Check(first.IsEmpty(), "case3 successful plating clears source");
    const FoodTag firstTag = MakeTag(DishId::FriedEgg, CookState::Cooked);
    Check(loadedPlates.state(0) == PlateState::Loaded &&
              loadedPlates.itemCount(0) == 1 &&
              loadedPlates.item(0, 0) == firstTag,
        "case3 loaded plate keeps first dish tag");
    Item second = MakeCookedEgg();
    const Item secondBefore = second;
    Check(loadedStation.PlateDish(second, DishId::FriedEgg, loadedPlates) ==
              PlatingResult::PlateNotFree,
        "case3 loaded plate rejects second dish");
    Check(second == secondBefore, "case3 loaded plate rejection preserves second dish");
    Check(loadedPlates.state(0) == PlateState::Loaded &&
              loadedPlates.itemCount(0) == 1 &&
              loadedPlates.item(0, 0) == firstTag,
        "case3 loaded plate keeps original contents");

    // 脏盘拒绝装菜：源食材保留，脏盘仍是 Dirty 且没有装菜。
    PlateSystem dirtyPlates(1);
    PlatingStation dirtyStation;
    Check(dirtyStation.PlacePlate(0, dirtyPlates) == PlatingResult::Ok,
        "case4 clean plate placed for dirty test");
    Item discarded = MakeCookedEgg();
    Check(dirtyStation.PlateDish(discarded, DishId::FriedEgg, dirtyPlates) == PlatingResult::Ok,
        "case4 dish plates before discard");
    Check(dirtyPlates.tryDiscardDish(0) == PlateResult::Ok,
        "case4 loaded plate can be emptied to dirty");
    Item cooked = MakeCookedEgg();
    const Item cookedBefore = cooked;
    Check(dirtyStation.PlateDish(cooked, DishId::FriedEgg, dirtyPlates) ==
              PlatingResult::PlateNotFree,
        "case4 dirty plate rejects dish");
    Check(cooked == cookedBefore, "case4 dirty plate rejection preserves source");
    Check(dirtyPlates.state(0) == PlateState::Dirty && dirtyPlates.itemCount(0) == 0,
        "case4 dirty plate stays dirty and empty");

    // 烤位容量为两份：第三份拒绝并保留在手中，已放入的两份不变。
    FryingPan grill;
    grill.SetMaxItems(2);
    Check(grill.MaxItems() == 2, "case5 grill capacity is two");
    Item pepper = MakePiece(IngredientId::Pepper);
    Item rice = MakePiece(IngredientId::Rice);
    Check(grill.Put(pepper) == FoodResult::Ok, "case5 first item enters grill");
    Check(grill.Put(rice) == FoodResult::Ok, "case5 second item enters grill");
    Item third = MakePiece(IngredientId::Egg);
    const Item thirdBefore = third;
    Check(grill.Put(third) == FoodResult::WokFull, "case5 third item is rejected by grill");
    Check(third == thirdBefore, "case5 grill rejection preserves source");
    Check(grill.Count() == 2, "case5 grill keeps its two items");

    // 无效盘号在转换食材前就拒绝，源物品也不变。
    PlateSystem invalidPlates(1);
    Item invalidHand = MakeCookedEgg();
    const Item invalidBefore = invalidHand;
    Check(PlatingStation::PlateDishOnPlate(
              kInvalidPlateId, invalidHand, DishId::FriedEgg, invalidPlates) ==
              PlatingResult::NoPlate,
        "case6 invalid plate id is rejected");
    Check(invalidHand == invalidBefore, "case6 invalid plate preserves source");

    return g_fail == 0;
}
}
