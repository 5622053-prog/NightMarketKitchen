#include "Gameplay/FoodSelfCheck.h"
#include "Gameplay/FriedEggSelfCheck.h"
#include "Gameplay/PickupSelfCheck.h"

// 自检独立入口 全部通过返回 0 有失败项返回 1
int main()
{
    if (!nmk::RunFoodSelfCheck() || !nmk::RunPickupSelfCheck())
    {
        return 1;
    }
    return nmk::RunFriedEggSelfCheck() ? 0 : 1;
}
