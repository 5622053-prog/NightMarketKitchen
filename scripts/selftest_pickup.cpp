#include "Gameplay/PickupSelfCheck.h"

// 自检独立入口 全部通过返回 0 有失败项返回 1
int main()
{
    return nmk::RunPickupSelfCheck() ? 0 : 1;
}
