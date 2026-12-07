// Classes/Plates/PlateSelfCheck.h
// 盘子规则的小范围自检入口，和 B 的 nmk::RunFoodSelfCheck() 同一套约定：
// A 的场景合并后在 GameScene::init() 里加一行 RunPlateSelfCheck() 就能看到结果，
// 不需要为了验证盘子规则先去做界面。

#ifndef NIGHTMARKETKITCHEN_PLATES_PLATESELFCHECK_H
#define NIGHTMARKETKITCHEN_PLATES_PLATESELFCHECK_H

namespace nmk {

// 全部通过打印 SELFCHECK PASS 并返回 true；
// 有失败项时逐条打印失败原因，返回 false。
bool RunPlateSelfCheck();

}  // namespace nmk

#endif  // NIGHTMARKETKITCHEN_PLATES_PLATESELFCHECK_H
