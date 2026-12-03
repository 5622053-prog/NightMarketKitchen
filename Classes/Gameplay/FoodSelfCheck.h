//食材模块自检 编译即验证 调用即跑行为
#pragma once
namespace nmk
{
//全部通过返回 true 并打印 SELFCHECK PASS
//有失败项则逐条打印并返回 false
bool RunFoodSelfCheck();
} // namespace nmk
