#include "Gameplay/PickupSelfCheck.h"
#include "Gameplay/EggCrate.h"
#include "Gameplay/EmptyTable.h"
#include "Gameplay/FoodRules.h"

#include <cstdio>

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

// 判断物品是不是一份整块未加热的生鸡蛋
bool IsSingleRawEgg(const Item& item)
{
    return item.kind == Item::Kind::Piece &&
        item.count == 1 &&
        item.parts[0].id == IngredientId::Egg &&
        item.parts[0].cut == CutState::Whole &&
        item.parts[0].cook == CookState::Raw &&
        item.parts[0].heatSeconds == 0.0f;
}
}

// 跑一遍鸡蛋箱与空桌的自检 全部通过返回 true 否则逐条打印失败项并返回 false
bool RunPickupSelfCheck()
{
    g_fail = 0;

    EggCrate crate;
    Item hand;
    Check(crate.Take(hand) == FoodResult::Ok, "case1 empty hand takes one egg");
    Check(IsSingleRawEgg(hand), "case1 one whole raw egg without heat");

    const Item handBefore = hand;
    Check(crate.Take(hand) == FoodResult::ReceiverOccupied,
        "case1 occupied hand cannot take again");
    Check(hand == handBefore, "case1 occupied hand unchanged");

    Item beefHand = MakePiece(IngredientId::Beef);
    const Item beefBefore = beefHand;
    Check(crate.Take(beefHand) == FoodResult::ReceiverOccupied,
        "case2 other held item also blocks pickup");
    Check(beefHand == beefBefore, "case2 other held item unchanged");

    EmptyTable table;
    Check(table.IsEmpty(), "case3 new table empty");
    Check(table.Peek() == nullptr, "case3 empty table peek returns null");
    const Item eggOnTable = hand;
    Check(table.Put(hand) == FoodResult::Ok, "case3 put egg on empty table");
    Check(table.Peek() != nullptr && *table.Peek() == eggOnTable,
        "case3 table holds the same egg");
    Check(hand == handBefore, "case3 put does not clear the caller");
    hand = Item{};
    Check(hand.IsEmpty() && table.Peek() != nullptr && IsSingleRawEgg(*table.Peek()),
        "case3 only one egg after caller clears hand");

    Item secondItem = MakePiece(IngredientId::Rice);
    const Item secondBefore = secondItem;
    Check(table.Put(secondItem) == FoodResult::SlotOccupied,
        "case4 occupied table rejects second item");
    Check(secondItem == secondBefore, "case4 second item unchanged");
    Check(table.Peek() != nullptr && *table.Peek() == eggOnTable,
        "case4 original table item unchanged");

    Item fullReceiver = MakePiece(IngredientId::Beef);
    const Item fullBefore = fullReceiver;
    Check(table.Take(fullReceiver) == FoodResult::ReceiverOccupied,
        "case5 occupied receiver cannot take from table");
    Check(fullReceiver == fullBefore, "case5 occupied receiver unchanged");
    Check(table.Peek() != nullptr && *table.Peek() == eggOnTable,
        "case5 refused take leaves table unchanged");

    Item returned;
    Check(table.Take(returned) == FoodResult::Ok, "case6 empty hand takes egg back");
    Check(returned == eggOnTable, "case6 returned item is the original egg");
    Check(table.IsEmpty(), "case6 table empty after successful take");

    Item emptyReceiver;
    Check(table.Take(emptyReceiver) == FoodResult::SlotEmpty,
        "case7 empty table rejects take");
    Check(emptyReceiver.IsEmpty(), "case7 empty take produces nothing");

    Check(table.Put(Item{}) == FoodResult::NoItemToPut,
        "case8 empty item cannot be put on table");
    Check(table.IsEmpty(), "case8 empty put leaves table empty");
    Check(table.Put(returned) == FoodResult::Ok, "case8 table accepts egg again");
    table.Clear();
    Check(table.IsEmpty() && table.Peek() == nullptr, "case8 clear empties table");

    Item nextHand;
    Check(crate.Take(nextHand) == FoodResult::Ok, "case9 cleared hand can take another egg");
    Check(IsSingleRawEgg(nextHand), "case9 second pickup is one raw egg");

    if (g_fail == 0)
    {
        std::printf("SELFCHECK PASS\n");
        return true;
    }
    std::printf("SELFCHECK FAIL: %d case(s) failed\n", g_fail);
    return false;
}
}
