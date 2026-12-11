// Classes/Plates/OrderBook.h
// 阶段 3：煎蛋订单与交单核对（C 维护）
//
// 依据：最终要求/夜市游戏_第三阶段三人开发与验收任务单.pdf 第 2 页 C 部分
//
//   ① 订单与交单核对（OrderBook）：支持生成至少一张煎蛋订单
//      （目标 FoodTag = MakeTag(DishId::FriedEgg, CookState::Cooked)）；
//      提供交单函数，先核对 state(id)==Loaded、itemCount(id)==1 且
//      item(id,0)==熟煎蛋 Tag，匹配才消除订单、加分并调用 plateSystem.tryServe(id, ...)。
//   ② 拒绝非法交单：空盘、生蛋、焦蛋、已交单的盘均拒绝并保留原状。
//
// 数据归属：
//   - 订单、总分、交单判定：C（本类）
//   - 盘状态、盘内容：C（PlateSystem）
//   - 盘子位置：A（OnRack / InHand / OnTable / AtPlating / InReturn / InSink）
//   - 食材与烹熟：B（FoodTypes / FoodRules）
//
// 交单顺序固定为「先只读核对，后消耗」：只有全部核对通过，
// 才会调用 PlateSystem::tryServe 把盘内容清空并转入 AwaitingReturn；
// 任何一步失败都不改盘子、不扣订单、不加分。

#ifndef NIGHTMARKETKITCHEN_PLATES_ORDERBOOK_H
#define NIGHTMARKETKITCHEN_PLATES_ORDERBOOK_H

#include <cstddef>
#include <cstdint>
#include <vector>

#include "Gameplay/FoodTypes.h"
#include "PlateSystem.h"

namespace nmk {

// 交单结果。失败原因要能直接变成玩家看得懂的提示，界面文案由 A 的 HUD 负责。
enum class OrderResult : std::uint8_t {
    Ok = 0,
    NoOrder,          // 当前没有未完成订单
    InvalidPlate,     // 盘号越界
    PlateNotLoaded,   // 盘不是"装了菜"：空盘、已交过、脏盘、正在洗都算
    WrongItemCount,   // 盘内件数不是 1（双拼两件也会被拒）
    WrongDish,        // 盘里的内容没有任何订单要（错菜，或熟度对不上）
    Undercooked,      // 还是生的
    Burnt,            // 已经焦了
    PlateRejected,    // 最后一步 PlateSystem::tryServe 意外失败（理论上不会出现）
};

// 日志/调试用；不拼中文
const char* ToString(OrderResult result);

// 一张订单：盘里应该是什么、值多少分
struct Order {
    FoodTag targetTag = kEmptyFoodTag;  // MakeTag(DishId::FriedEgg, CookState::Cooked)
    int points = 0;                     // 由 ScoreRules 计算
};

// 煎蛋订单簿。阶段 3 允许同时挂多张（全部是煎蛋），交单时按最早一张匹配。
class OrderBook {
public:
    // 重开：清空所有订单和分数
    void reset();

    // 追加一张煎蛋订单；可以调用多次，形成多张同菜订单
    void addFriedEggOrder();

    bool hasOrder() const;
    std::size_t orderCount() const;

    // 最早一张订单的目标内容；没有订单返回 kEmptyFoodTag
    FoodTag targetTag() const;

    int score() const;

    // 交单：先核对订单与盘内内容，全部通过才消耗并加分。
    // 失败时订单、分数、盘子内容都不变。
    //
    // 调用前提（由 A 的出餐口交互保证，C 无法验证）：
    //   - 该盘此刻就在出餐口；
    //   - 该盘由玩家手持（heldPlateId_）；
    //   - 盘号来自 A 的位置记录，不是随手传的。
    OrderResult tryServe(PlateId id, PlateSystem& plates);

private:
    std::vector<Order> orders_;
    int score_ = 0;
};

}  // namespace nmk

#endif  // NIGHTMARKETKITCHEN_PLATES_ORDERBOOK_H
