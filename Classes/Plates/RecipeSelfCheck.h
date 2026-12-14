// Classes/Plates/RecipeSelfCheck.h
// 阶段 4：五菜配方匹配的自检入口。

#ifndef NIGHTMARKETKITCHEN_PLATES_RECIPESELFCHECK_H
#define NIGHTMARKETKITCHEN_PLATES_RECIPESELFCHECK_H

namespace nmk {

// 全部通过打印 SELFCHECK PASS 并返回 true；
// 有失败项时逐条打印 [FAIL]，返回 false。
bool RunRecipeSelfCheck();

}  // namespace nmk

#endif  // NIGHTMARKETKITCHEN_PLATES_RECIPESELFCHECK_H
