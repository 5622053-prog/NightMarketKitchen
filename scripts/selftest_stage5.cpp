#include "Gameplay/Stage4SelfCheck.h"
#include "Gameplay/Stage5SelfCheck.h"

// 第五阶段自检独立入口：先跑阶段四回归，再跑烤位与四道菜
int main()
{
    if (!nmk::RunStage4SelfCheck())
    {
        return 1;
    }
    return nmk::RunStage5SelfCheck() ? 0 : 1;
}
