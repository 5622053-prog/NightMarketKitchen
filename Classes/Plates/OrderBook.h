// Classes/Plates/OrderBook.h
// 阶段 4：多菜订单、每单独立倒计时、超时移除（C 维护）
//
// 依据：最终要求/夜市游戏_第四阶段三天工作方针.pdf 第 2 页
//   「OrderBook 增加各单独立剩余时间及五菜生成，当前最多同时 3 单；
//     正确交付只消最早生成且未超时的同菜订单；HUD 用只读查询。」
//
// 数据归属：
//   - 订单、每单剩余时间、总分：C（本类）
//   - 盘状态、盘内容：C（PlateSystem）
//   - 盘子位置：A
//   - 食材与烹熟：B
//
// 时间约定：
//   - A 每帧把同一份有效 dt 传给 update()；
//   - Paused / Finished 时 A 不调或传 0，C 不推进任何订单；
//   - Playing 时 A 先 update() 移除过期单，再允许 tryServe()；
//   - 剩余时间 <= 0 的订单不可得分。
//
// 交单顺序仍是「先只读核对，后消耗」：只有全部核对通过，才调用
// PlateSystem::tryServe 清空盘内容并转 AwaitingReturn；失败不改盘、不改单、不加分。

#ifndef NIGHTMARKETKITCHEN_PLATES_ORDERBOOK_H
#define NIGHTMARKETKITCHEN_PLATES_ORDERBOOK_H

#include <cstddef>
#include <cstdint>
#include <vector>

#include "Gameplay/FoodTypes.h"
#include "PlateSystem.h"

namespace nmk {

// 同时最多挂几张订单（阶段 4 文档建议值，试玩后可调）
constexpr std::size_t kMaxOrders = 3;

// 订单默认存活秒数；A 也可以在 addOrder 时显式传自己的值
constexpr float kDefaultOrderSeconds = 45.0f;

// 阶段 7 首轮：开局 1 单、同时 2 单、补单 10 秒；
// 单料订单 55 秒、多料订单 70 秒。
constexpr std::size_t kStage7MaxOrders = 2;
float OrderSecondsForDish(DishId dish);

// 交单结果。失败原因要能直接变成玩家看得懂的提示，界面文案由 A 的 HUD 负责。
enum class OrderResult : std::uint8_t {
    Ok = 0,
    NoOrder,          // 当前没有未完成订单（空，或全部已过期）
    InvalidPlate,     // 盘号越界
    PlateNotLoaded,   // 盘不是"装了菜"：空盘、已交过、脏盘、正在洗都算
    WrongItemCount,   // 盘内件数不是 1（双拼两件也会被拒）
    WrongDish,        // 盘里的内容没有任何订单要（错菜，或熟度对不上）
    Undercooked,      // 还是生的
    Burnt,            // 已经焦了
    PlateRejected,    // 最后一步 PlateSystem::tryServe 意外失败（理论上不会出现）
    OrderExpired,     // 盘里的菜对应订单已超时，不能得分（防御性返回）
};

// 日志/调试用；不拼中文
const char* ToString(OrderResult result);

// 一张订单：要什么菜、值多少分、还剩多少秒
struct Order {
    std::uint32_t id = 0;                  // 创建序号，用于 HUD 稳定标识
    FoodTag targetTag = kEmptyFoodTag;     // MakeTag(dish, Cooked)
    DishId dish = DishId::None;
    int points = 0;                        // 由 ScoreRules 计算
    float remaining = 0.0f;                // 剩余秒数，<=0 表示已过期
    float timeLimit = 0.0f;                // 创建时的总时长，供 HUD 画进度
};

// 订单簿：最多 kMaxOrders 张，按创建顺序保存。
// 同菜多单时，交单只消最早创建且未过期的那一张。
class OrderBook {
public:
    // 重开：清空所有订单、分数和订单序号
    void reset();

    // 阶段 7 可在新一局开始前调整同时订单上限；旧自检默认仍用 kMaxOrders。
    void setMaxOrders(std::size_t maxOrders);
    std::size_t maxOrders() const { return maxOrders_; }

    // 追加一张指定菜的订单；超过上限、无效菜或 0 分菜返回 false，状态不变。
    // timeLimitSeconds <= 0 或非有限值时使用 kDefaultOrderSeconds。
    bool addOrder(DishId dish, float timeLimitSeconds = kDefaultOrderSeconds);

    // 阶段 3 兼容：追加一张煎蛋订单（内部走 addOrder）
    void addFriedEggOrder();

    // 推进所有订单的剩余时间；dt <= 0 或非有限值时不改变任何状态。
    // 推进后剩余时间 <= 0 的订单会被移除。
    void update(float dt);

    bool hasOrder() const;        // 是否还有订单（可能包含已过期但尚未 update 的）
    bool hasValidOrder() const;   // 是否还有 remaining > 0 的订单
    std::size_t orderCount() const;

    // 最早一张"未过期"订单的目标内容；没有有效订单返回 kEmptyFoodTag
    FoodTag targetTag() const;

    int score() const;

    // 交单：先核对订单与盘内内容，全部通过才消耗并加分。
    // 失败时订单、分数、盘子内容都不变。
    //
    // 调用前提（由 A 的出餐口交互保证，C 无法验证）：
    //   - 该盘此刻就在出餐口；
    //   - 该盘由玩家手持；
    //   - 盘号来自 A 的位置记录。
    OrderResult tryServe(PlateId id, PlateSystem& plates);

    // HUD 只读查询；下标越界时返回安全默认值，不抛异常。
    std::uint32_t orderIdAt(std::size_t index) const;
    DishId orderDishAt(std::size_t index) const;
    FoodTag orderTagAt(std::size_t index) const;
    float orderRemainingAt(std::size_t index) const;
    float orderTimeLimitAt(std::size_t index) const;
    bool orderValidAt(std::size_t index) const;

private:
    std::vector<Order> orders_;
    int score_ = 0;
    std::uint32_t nextOrderId_ = 1;
    std::size_t maxOrders_ = kMaxOrders;
};

}  // namespace nmk

#endif  // NIGHTMARKETKITCHEN_PLATES_ORDERBOOK_H
