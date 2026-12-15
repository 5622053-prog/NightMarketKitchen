#include "Gameplay/FoodSelfCheck.h"
#include "Gameplay/FriedEggSelfCheck.h"
#include "Gameplay/PickupSelfCheck.h"
#include "Gameplay/Stage4SelfCheck.h"

// 第四阶段自检独立入口 全部通过返回 0 有失败项返回 1
int main()
{
    if (!nmk::RunFoodSelfCheck() ||
        !nmk::RunPickupSelfCheck() ||
        !nmk::RunFriedEggSelfCheck())
    {
        return 1;
    }
    return nmk::RunStage4SelfCheck() ? 0 : 1;
}
