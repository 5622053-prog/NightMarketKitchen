//食材模块自检
//这个文件的作用是让工程真正编译到食材模块 并提供一个可调用的行为验证入口
#include "Gameplay/FoodSelfCheck.h"
#include "Gameplay/Beef.h"
#include "Gameplay/Egg.h"
#include "Gameplay/Rice.h"
#include "Gameplay/FoodSlot.h"
#include <cmath>
#include <cstdio>
#include <memory>
namespace nmk
{
namespace
{
int g_fail = 0;
//失败时打印是哪一项 便于定位
void Check(bool ok, const char* what)
{
    if (!ok)
    {
        std::printf("SELFCHECK FAIL: %s\n", what);
        ++g_fail;
    }
}
bool Near(float a, float b)
{
    return std::fabs(a - b) < 0.001f;
}
} // namespace

bool RunFoodSelfCheck()
{
    g_fail = 0;

    //牛肉 必须切配才能下锅
    std::unique_ptr<FoodItem> beef(new Beef());
    Check(beef->Id() == IngredientId::Beef, "beef id");
    Check(beef->RequiresCut(), "beef requires cut");
    Check(!beef->CanHeat(), "whole beef rejected");
    beef->SetCut(CutState::Cuted);
    Check(beef->CanHeat(), "cuted beef accepted");

    //牛肉 4 秒熟 9 秒焦
    beef->Tick(2.0f, true);
    Check(beef->Cook() == CookState::Raw, "beef raw at 2s");
    beef->Tick(2.0f, true);
    Check(beef->Cook() == CookState::Cooked, "beef cooked at 4s");
    beef->Tick(5.0f, true);
    Check(beef->Cook() == CookState::Burnt, "beef burnt at 9s");
    Check(!beef->IsEdible(), "burnt beef not edible");

    //焦是终态 继续加热不再变化
    beef->Tick(100.0f, true);
    Check(Near(beef->HeatSeconds(), 9.0f), "burnt beef frozen");

    //不在火上 或 dt<=0 不推进
    std::unique_ptr<FoodItem> beef2(new Beef());
    beef2->SetCut(CutState::Cuted);
    beef2->Tick(3.0f, true);
    beef2->Tick(9.0f, false);
    Check(Near(beef2->HeatSeconds(), 3.0f), "off heat no progress");
    beef2->Tick(0.0f, true);
    Check(Near(beef2->HeatSeconds(), 3.0f), "zero dt no progress");

    //半熟取出 稍后回锅 累计受热保留
    beef2->Tick(1.0f, true);
    Check(beef2->Cook() == CookState::Cooked, "back to heat cooks");

    //米饭 不需要切 3 秒熟
    std::unique_ptr<FoodItem> rice(new Rice());
    Check(!rice->RequiresCut(), "rice needs no cut");
    Check(rice->CanHeat(), "rice heats directly");
    rice->Tick(1.5f, true);
    Check(rice->Cook() == CookState::Raw, "rice raw at 1.5s");
    rice->Tick(1.5f, true);
    Check(rice->Cook() == CookState::Cooked, "rice cooked at 3s");

    //鸡蛋 2 秒熟 6 秒焦
    std::unique_ptr<FoodItem> egg(new Egg());
    egg->Tick(2.0f, true);
    Check(egg->Cook() == CookState::Cooked, "egg cooked at 2s");
    egg->Tick(4.0f, true);
    Check(egg->Cook() == CookState::Burnt, "egg burnt at 6s");

    //参数自洽 烧焦时间必须大于变熟时间
    Check(beef->BurnSeconds() > beef->CookSeconds(), "beef burn > cook");
    Check(rice->BurnSeconds() > rice->CookSeconds(), "rice burn > cook");
    Check(egg->BurnSeconds() > egg->CookSeconds(), "egg burn > cook");

    //槽位 基本语义
    FoodSlot slot;
    Check(slot.IsEmpty(), "new slot empty");
    Check(slot.Take() == nullptr, "take empty returns null");
    Check(slot.Put(std::unique_ptr<FoodItem>(new Beef())), "put beef");
    Check(slot.IsOccupied(), "slot occupied");
    Check(slot.Item().Id() == IngredientId::Beef, "slot holds beef");
    Check(!slot.Put(std::unique_ptr<FoodItem>(new Rice())), "second put fails");
    Check(slot.Item().Id() == IngredientId::Beef, "slot content unchanged");
    Check(!slot.Put(nullptr), "null put rejected");

    std::unique_ptr<FoodItem> taken = slot.Take();
    Check(taken != nullptr, "take returns item");
    Check(taken->Id() == IngredientId::Beef, "taken is beef");
    Check(slot.IsEmpty(), "slot empty after take");

    slot.Put(std::unique_ptr<FoodItem>(new Egg()));
    slot.Clear();
    Check(slot.IsEmpty(), "clear empties slot");

    //槽位里的食材也能被加工
    FoodSlot pan;
    pan.Put(std::unique_ptr<FoodItem>(new Rice()));
    pan.Item().Tick(3.0f, true);
    Check(pan.Item().Cook() == CookState::Cooked, "cook inside slot");

    if (g_fail == 0)
    {
        std::printf("SELFCHECK PASS\n");
        return true;
    }
    std::printf("SELFCHECK FAILED: %d\n", g_fail);
    return false;
}
} // namespace nmk
