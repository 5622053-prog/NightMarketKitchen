// Classes/Plates/OrderSelfCheck.h
// 阶段 3/4：订单、倒计时与回收洗盘闭环的自检入口。

#ifndef NIGHTMARKETKITCHEN_PLATES_ORDERSELFCHECK_H
#define NIGHTMARKETKITCHEN_PLATES_ORDERSELFCHECK_H

namespace nmk {

// 全部通过打印 SELFCHECK PASS 并返回 true；
// 有失败项时逐条打印 [FAIL]，返回 false。
bool RunOrderSelfCheck();

// 阶段 4：多菜订单、每单倒计时、超时移除、最早有效同菜单匹配。
bool RunStage4OrderSelfCheck();

}  // namespace nmk

#endif  // NIGHTMARKETKITCHEN_PLATES_ORDERSELFCHECK_H
