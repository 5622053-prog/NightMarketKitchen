#pragma once

namespace nmk
{
// 跑一遍食材规则的自检 全部通过返回 true 并打印 SELFCHECK PASS 否则逐条打印失败项并返回 false
bool RunFoodSelfCheck();
}
