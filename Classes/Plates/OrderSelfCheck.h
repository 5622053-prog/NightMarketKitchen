// Classes/Plates/OrderSelfCheck.h
// 阶段 3：订单与回收洗盘闭环的自检入口。

#ifndef NIGHTMARKETKITCHEN_PLATES_ORDERSELFCHECK_H
#define NIGHTMARKETKITCHEN_PLATES_ORDERSELFCHECK_H

namespace nmk {

// 全部通过打印 SELFCHECK PASS 并返回 true；
// 有失败项时逐条打印 [FAIL]，返回 false。
bool RunOrderSelfCheck();

}  // namespace nmk

#endif  // NIGHTMARKETKITCHEN_PLATES_ORDERSELFCHECK_H
