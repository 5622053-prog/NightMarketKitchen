// Classes/Plates/OrderSelfCheck.cpp
// 阶段 3 自检：煎蛋订单、非法交单、加分仅一次、回收洗盘同盘再用。
//
// 依据：最终要求/夜市游戏_第三阶段三人开发与验收任务单.pdf 第 2 页 C ②
//   「写出覆盖 正确交单 → 加分仅一次 → 原盘变脏 → 水槽按住 F 洗净 → 同盘再用 的自检」

#include "OrderSelfCheck.h"

#include <cstdio>
#include <limits>

#include "OrderBook.h"
#include "PlateSystem.h"
#include "ScoreRules.h"

namespace nmk {
namespace {

int g_checks = 0;
int g_failures = 0;

void check(bool condition, const char* what) {
    ++g_checks;
    if (condition) {
        std::printf("[PASS] %s\n", what);
    } else {
        std::printf("[FAIL] %s\n", what);
        ++g_failures;
    }
}

const FoodTag kCookedEggTag = MakeTag(DishId::FriedEgg, CookState::Cooked);
const FoodTag kRawEggTag = MakeTag(DishId::FriedEgg, CookState::Raw);
const FoodTag kBurntEggTag = MakeTag(DishId::FriedEgg, CookState::Burnt);
const FoodTag kFriedRiceTag = MakeTag(DishId::FriedRice, CookState::Cooked);

}  // namespace

bool RunOrderSelfCheck() {
    g_checks = 0;
    g_failures = 0;

    OrderBook book;
    PlateSystem plates;

    // ---- 1. 初始：没有订单，分数 0 ----
    check(!book.hasOrder(), "case1 no order at start");
    check(book.orderCount() == 0u, "case1 order count is 0");
    check(book.score() == 0, "case1 score is 0");
    check(book.targetTag() == kEmptyFoodTag, "case1 target tag is empty");
    check(book.tryServe(0, plates) == OrderResult::NoOrder,
          "case1 serving without an order is refused");

    // ---- 2. 多张煎蛋订单：目标编号是熟煎蛋 ----
    book.addFriedEggOrder();
    book.addFriedEggOrder();
    check(book.hasOrder() && book.orderCount() == 2u, "case2 two fried egg orders queued");
    check(book.targetTag() == kCookedEggTag, "case2 target tag is cooked fried egg");
    check(book.score() == 0, "case2 score still 0 before serving");

    // ---- 3. 非法盘号与空盘 ----
    check(book.tryServe(99, plates) == OrderResult::InvalidPlate,
          "case3 an id beyond the last plate is refused");
    check(book.tryServe(0, plates) == OrderResult::PlateNotLoaded,
          "case3 an empty plate cannot be served");
    check(book.orderCount() == 2u && book.score() == 0,
          "case3 refused serve keeps orders and score");

    // 脏盘也不能交：用一只独立的盘系统造出 Dirty
    PlateSystem dirtyPlates;
    FoodTag dirtyServed = kEmptyFoodTag;
    check(dirtyPlates.tryPlate(0, kCookedEggTag) == PlateResult::Ok &&
              dirtyPlates.tryServe(0, &dirtyServed) == PlateResult::Ok,
          "case3 plate served to become awaiting return");
    dirtyPlates.update(dirtyPlates.returnDelay() + 0.1f, false);
    check(dirtyPlates.state(0) == PlateState::Dirty, "case3 plate is dirty");
    check(book.tryServe(0, dirtyPlates) == OrderResult::PlateNotLoaded,
          "case3 a dirty plate cannot be served");

    // ---- 4. 生蛋：拒绝，盘内容保留 ----
    check(plates.tryPlate(0, kRawEggTag) == PlateResult::Ok, "case4 raw egg put on plate 0");
    check(book.tryServe(0, plates) == OrderResult::Undercooked,
          "case4 a raw fried egg is refused");
    check(plates.state(0) == PlateState::Loaded && plates.itemCount(0) == 1u,
          "case4 raw egg stays on the plate");
    check(book.orderCount() == 2u && book.score() == 0,
          "case4 raw egg does not change orders or score");

    // ---- 5. 焦蛋：拒绝 ----
    plates.reset();
    check(plates.tryPlate(0, kBurntEggTag) == PlateResult::Ok, "case5 burnt egg put on plate 0");
    check(book.tryServe(0, plates) == OrderResult::Burnt, "case5 a burnt fried egg is refused");
    check(plates.state(0) == PlateState::Loaded, "case5 burnt egg stays on the plate");

    // ---- 6. 错菜：炒饭不能当煎蛋交 ----
    plates.reset();
    check(plates.tryPlate(0, kFriedRiceTag) == PlateResult::Ok, "case6 fried rice put on plate 0");
    check(book.tryServe(0, plates) == OrderResult::WrongDish,
          "case6 a different dish is refused");

    // ---- 7. 两件菜：阶段 3 的煎蛋订单只要 1 件 ----
    plates.reset();
    check(plates.tryPlate(0, kCookedEggTag) == PlateResult::Ok &&
              plates.tryAddItem(0, kCookedEggTag) == PlateResult::Ok,
          "case7 two items on plate 0");
    check(book.tryServe(0, plates) == OrderResult::WrongItemCount,
          "case7 two items are refused by a one-item order");
    check(plates.itemCount(0) == 2u, "case7 refused serve keeps both items");

    // ---- 8. 正确的熟煎蛋：交单成功，加分一次 ----
    plates.reset();
    check(plates.tryPlate(0, kCookedEggTag) == PlateResult::Ok, "case8 cooked egg put on plate 0");
    check(book.tryServe(0, plates) == OrderResult::Ok, "case8 cooked fried egg served");
    check(book.score() == kFriedEggScore, "case8 score becomes 1");
    check(book.orderCount() == 1u, "case8 one order left");
    check(plates.state(0) == PlateState::AwaitingReturn && plates.itemCount(0) == 0u,
          "case8 plate awaits return and holds nothing");
    check(book.targetTag() == kCookedEggTag,
          "case8 the remaining order is still a cooked fried egg");

    // ---- 9. 同一只盘再交：拒绝，分数不重复 ----
    check(book.tryServe(0, plates) == OrderResult::PlateNotLoaded,
          "case9 the same plate cannot be served twice");
    check(book.score() == kFriedEggScore && book.orderCount() == 1u,
          "case9 failed second serve keeps score and order");

    // ---- 10. 第二只盘交第二张订单，分数变 2 ----
    check(plates.tryPlate(1, kCookedEggTag) == PlateResult::Ok, "case10 cooked egg put on plate 1");
    check(book.tryServe(1, plates) == OrderResult::Ok, "case10 second order served");
    check(book.score() == (2 * kFriedEggScore) && book.orderCount() == 0u, "case10 score is 2 and no order left");
    check(book.targetTag() == kEmptyFoodTag, "case10 no order means no target tag");
    check(book.tryServe(1, plates) == OrderResult::NoOrder,
          "case10 serving again after all orders is refused");

    // ---- 11. 回收 3 秒变脏，水槽按住 F 洗净，同盘再用 ----
    plates.update(plates.returnDelay() + 0.1f, false);
    check(plates.state(0) == PlateState::Dirty && plates.state(1) == PlateState::Dirty,
          "case11 both served plates become dirty after the return delay");
    check(plates.tryBeginWash(0) == PlateResult::Ok, "case11 dirty plate 0 into sink");
    plates.update(plates.washDuration() + 0.1f, true);
    check(plates.tryFinishWash(0) == PlateResult::Ok, "case11 washed plate 0 leaves sink");
    check(plates.state(0) == PlateState::Free && plates.itemCount(0) == 0u,
          "case11 plate 0 is free and empty again");

    book.addFriedEggOrder();
    check(book.orderCount() == 1u && book.score() == (2 * kFriedEggScore), "case11 a new order is queued");
    check(plates.tryPlate(0, kCookedEggTag) == PlateResult::Ok,
          "case11 the same plate takes a new fried egg");
    check(book.tryServe(0, plates) == OrderResult::Ok && book.score() == (3 * kFriedEggScore),
          "case11 the same plate serves again and scores 3");

    // ---- 12. 重开：订单与分数清空，盘子也能重置 ----
    book.reset();
    check(!book.hasOrder() && book.orderCount() == 0u, "case12 reset clears orders");
    check(book.score() == 0 && book.targetTag() == kEmptyFoodTag,
          "case12 reset clears score and target");
    plates.reset();
    check(plates.countInState(PlateState::Free) == plates.plateCount() &&
              plates.checkInvariants(),
          "case12 plates reset and invariants hold");

    std::printf("[summary] %d checks, %d failed\n", g_checks, g_failures);
    if (g_failures == 0) {
        std::printf("SELFCHECK PASS\n");
        return true;
    }
    std::printf("SELFCHECK FAIL: %d case(s) failed\n", g_failures);
    return false;
}

bool RunStage4OrderSelfCheck() {
    g_checks = 0;
    g_failures = 0;

    OrderBook book;
    PlateSystem plates(4);

    // ---- 13. 多菜订单、上限 3、只读查询 ----
    book.reset();
    check(book.addOrder(DishId::FriedEgg, 10.0f), "case13 egg order added with 10s");
    check(book.addOrder(DishId::FriedRice, 20.0f), "case13 rice order added with 20s");
    check(book.addOrder(DishId::EggFriedRice, 30.0f), "case13 egg rice order added with 30s");
    check(!book.addOrder(DishId::BeefFriedRice, 40.0f),
          "case13 the fourth order is refused by the cap");
    check(book.orderCount() == 3u, "case13 three orders are queued");
    check(book.orderIdAt(0) == 1u && book.orderIdAt(1) == 2u && book.orderIdAt(2) == 3u,
          "case13 order ids follow creation order");
    check(book.orderDishAt(0) == DishId::FriedEgg &&
              book.orderDishAt(1) == DishId::FriedRice &&
              book.orderDishAt(2) == DishId::EggFriedRice,
          "case13 dishes are readable by index");
    check(book.orderRemainingAt(0) == 10.0f && book.orderRemainingAt(1) == 20.0f &&
              book.orderRemainingAt(2) == 30.0f,
          "case13 remaining times are independent");
    check(book.orderTimeLimitAt(0) == 10.0f && book.orderTimeLimitAt(2) == 30.0f,
          "case13 time limits are kept for HUD");
    check(book.orderValidAt(0) && book.orderValidAt(1) && book.orderValidAt(2),
          "case13 all three orders start valid");
    check(book.targetTag() == MakeTag(DishId::FriedEgg, CookState::Cooked),
          "case13 target tag is the oldest valid order");
    check(book.orderIdAt(99) == 0u && book.orderDishAt(99) == DishId::None &&
              book.orderTagAt(99) == kEmptyFoodTag && book.orderRemainingAt(99) == 0.0f &&
              book.orderTimeLimitAt(99) == 0.0f && !book.orderValidAt(99),
          "case13 out-of-range queries return safe defaults");

    // ---- 14. 时间推进、暂停、移除 ----
    book.update(0.0f);
    check(book.orderRemainingAt(0) == 10.0f, "case14 dt 0 does not advance orders");
    book.update(-1.0f);
    check(book.orderRemainingAt(0) == 10.0f, "case14 negative dt does not advance orders");
    book.update(std::numeric_limits<float>::quiet_NaN());
    check(book.orderRemainingAt(0) == 10.0f, "case14 NaN dt does not advance orders");

    book.update(5.0f);
    check(book.orderCount() == 3u && book.orderRemainingAt(0) == 5.0f &&
              book.orderRemainingAt(1) == 15.0f && book.orderRemainingAt(2) == 25.0f,
          "case14 five seconds are subtracted from every order");
    book.update(5.0f);
    check(book.orderCount() == 2u && book.orderDishAt(0) == DishId::FriedRice,
          "case14 the expired egg order is removed first");
    check(book.orderRemainingAt(0) == 10.0f && book.orderRemainingAt(1) == 20.0f,
          "case14 the remaining orders keep their own times");
    book.update(10.0f);
    check(book.orderCount() == 1u && book.orderDishAt(0) == DishId::EggFriedRice,
          "case14 the expired rice order is removed");
    book.update(10.0f);
    check(!book.hasOrder() && !book.hasValidOrder() && book.orderCount() == 0u &&
              book.targetTag() == kEmptyFoodTag,
          "case14 all expired orders are removed");
    check(book.score() == 0, "case14 expiring orders does not change score");

    // ---- 15. 同菜多单只消最早一张 ----
    book.reset();
    plates.reset();
    book.addOrder(DishId::FriedEgg, 10.0f);
    book.addOrder(DishId::FriedEgg, 20.0f);
    check(plates.tryPlate(0, kCookedEggTag) == PlateResult::Ok,
          "case15 cooked egg placed for the first of two orders");
    check(book.tryServe(0, plates) == OrderResult::Ok && book.score() == kFriedEggScore,
          "case15 one fried egg order is served");
    check(book.orderCount() == 1u && book.orderIdAt(0) == 2u,
          "case15 the earliest order is consumed, the later one remains");

    // ---- 16. 最后一帧交单 / 到点不得分 ----
    book.reset();
    plates.reset();
    book.addOrder(DishId::FriedEgg, 1.0f);
    book.update(0.5f);
    check(book.orderRemainingAt(0) == 0.5f && book.orderValidAt(0),
          "case16 half a second remains and the order is still valid");
    check(plates.tryPlate(0, kCookedEggTag) == PlateResult::Ok,
          "case16 cooked egg placed before the last-frame serve");
    check(book.tryServe(0, plates) == OrderResult::Ok && book.score() == kFriedEggScore,
          "case16 serving on the last valid frame scores");

    book.reset();
    plates.reset();
    book.addOrder(DishId::FriedEgg, 1.0f);
    book.update(1.0f);
    check(book.orderCount() == 0u && book.score() == 0,
          "case16 an order reaching zero is removed");
    check(plates.tryPlate(0, kCookedEggTag) == PlateResult::Ok,
          "case16 cooked egg placed after expiry");
    check(book.tryServe(0, plates) == OrderResult::NoOrder && book.score() == 0,
          "case16 serving after expiry scores nothing");
    check(plates.state(0) == PlateState::Loaded && plates.itemCount(0) == 1u,
          "case16 expired serve keeps the plate and its dish");

    // ---- 17. 多菜订单按各自分值结算 ----
    book.reset();
    plates.reset();
    book.addOrder(DishId::FriedRice, 10.0f);
    book.addOrder(DishId::BeefEggFriedRice, 20.0f);
    book.addOrder(DishId::EggFriedRice, 30.0f);
    check(plates.tryPlate(0, kFriedRiceTag) == PlateResult::Ok,
          "case17 fried rice placed");
    check(book.tryServe(0, plates) == OrderResult::Ok && book.score() == kFriedEggScore,
          "case17 fried rice is worth 1");
    check(book.targetTag() == MakeTag(DishId::BeefEggFriedRice, CookState::Cooked),
          "case17 next target is the beef egg fried rice");
    check(plates.tryPlate(1, MakeTag(DishId::BeefEggFriedRice, CookState::Cooked)) ==
              PlateResult::Ok,
          "case17 beef egg fried rice placed");
    check(book.tryServe(1, plates) == OrderResult::Ok &&
              book.score() == kFriedRiceScore + kBeefEggFriedRiceScore,
          "case17 beef egg fried rice adds its own score");
    check(plates.tryPlate(2, MakeTag(DishId::EggFriedRice, CookState::Cooked)) ==
              PlateResult::Ok,
          "case17 egg fried rice placed");
    check(book.tryServe(2, plates) == OrderResult::Ok &&
              book.score() == kFriedRiceScore + kBeefEggFriedRiceScore + kEggFriedRiceScore,
          "case17 egg fried rice adds its own score");

    book.reset();
    plates.reset();
    book.addOrder(DishId::BeefFriedRice, 10.0f);
    check(plates.tryPlate(0, MakeTag(DishId::BeefFriedRice, CookState::Cooked)) ==
              PlateResult::Ok,
          "case17 beef fried rice placed");
    check(book.tryServe(0, plates) == OrderResult::Ok && book.score() == kBeefFriedRiceScore,
          "case17 beef fried rice is worth kBeefFriedRiceScore");

    // ---- 18. 错菜不消单、不扣盘 ----
    book.reset();
    plates.reset();
    book.addOrder(DishId::FriedRice, 10.0f);
    check(plates.tryPlate(0, MakeTag(DishId::EggFriedRice, CookState::Cooked)) ==
              PlateResult::Ok,
          "case18 wrong dish placed");
    check(book.tryServe(0, plates) == OrderResult::WrongDish && book.score() == 0,
          "case18 wrong dish is refused without scoring");
    check(book.orderCount() == 1u && book.orderIdAt(0) == 1u,
          "case18 wrong dish keeps the order");
    check(plates.state(0) == PlateState::Loaded && plates.itemCount(0) == 1u,
          "case18 wrong dish keeps the plate content");

    // ---- 19. 超时后可以补新单；reset 清空并重置 id ----
    book.reset();
    book.addOrder(DishId::FriedEgg, 5.0f);
    book.addOrder(DishId::FriedRice, 5.0f);
    book.addOrder(DishId::EggFriedRice, 5.0f);
    check(!book.addOrder(DishId::BeefFriedRice, 5.0f),
          "case19 the fourth order is still refused at the cap");
    book.update(5.0f);
    check(book.orderCount() == 0u, "case19 all expired orders are removed");
    check(book.addOrder(DishId::BeefEggFriedRice, 45.0f),
          "case19 a new order can be added after expiry");
    check(book.orderIdAt(0) == 4u, "case19 order id continues after removal");

    book.reset();
    check(book.score() == 0 && book.orderCount() == 0u &&
              book.targetTag() == kEmptyFoodTag,
          "case19 reset clears orders and score");
    book.addOrder(DishId::FriedEgg, 10.0f);
    check(book.orderIdAt(0) == 1u, "case19 reset restarts order ids");

    // ---- 20. 默认时长、无效菜、非法时长 ----
    book.reset();
    check(!book.addOrder(DishId::None, 10.0f), "case20 None dish is refused");
    // === [本步新增：第五阶段] begin ===
    check(!book.addOrder(static_cast<DishId>(999), 10.0f),
          "case20 unknown dish without score is refused");
    // === [本步新增：第五阶段] end ===
    check(book.orderCount() == 0u, "case20 invalid orders do not change the book");
    check(book.addOrder(DishId::FriedRice), "case20 default order time is accepted");
    check(book.orderTimeLimitAt(0) == kDefaultOrderSeconds &&
              book.orderRemainingAt(0) == kDefaultOrderSeconds,
          "case20 default time is used when no limit is given");
    book.reset();
    check(book.addOrder(DishId::FriedEgg, -3.0f), "case20 negative limit falls back");
    check(book.orderTimeLimitAt(0) == kDefaultOrderSeconds,
          "case20 negative limit uses the default");
    book.reset();
    check(book.addOrder(DishId::FriedEgg,
                        std::numeric_limits<float>::infinity()),
          "case20 infinite limit falls back");
    check(book.orderTimeLimitAt(0) == kDefaultOrderSeconds,
          "case20 infinite limit uses the default");

    // ---- 21. 阶段 8：两单上限、不同菜只消对应单、重复按 E 不得分 ----
    book.reset();
    plates.reset();
    book.setMaxOrders(kStage7MaxOrders);
    check(book.addOrder(DishId::FriedEgg, 20.0f), "case21 first order accepted under cap 2");
    check(book.addOrder(DishId::FriedRice, 30.0f), "case21 second order accepted under cap 2");
    check(!book.addOrder(DishId::EggFriedRice, 40.0f),
          "case21 third order is refused under the playable cap of 2");
    check(plates.tryPlate(0, kCookedEggTag) == PlateResult::Ok,
          "case21 cooked egg placed for the first order");
    check(book.tryServe(0, plates) == OrderResult::Ok && book.score() == kFriedEggScore,
          "case21 serving one order scores only that dish");
    check(book.orderCount() == 1u && book.orderDishAt(0) == DishId::FriedRice,
          "case21 the other order remains");
    check(book.orderRemainingAt(0) == 30.0f,
          "case21 the other order keeps its own countdown");
    check(book.tryServe(0, plates) == OrderResult::PlateNotLoaded && book.score() == kFriedEggScore,
          "case21 pressing serve again with the same plate does not score");
    book.setMaxOrders(kMaxOrders);

    // ---- 22. 同菜两单：第一单过期后只能匹配有效的第二单 ----
    book.reset();
    plates.reset();
    check(book.addOrder(DishId::FriedEgg, 5.0f), "case22 first egg order inserted");
    check(book.addOrder(DishId::FriedEgg, 30.0f), "case22 second egg order inserted");
    book.update(6.0f);
    check(book.orderCount() == 1u && book.orderIdAt(0) == 2u,
          "case22 expired first egg order is removed");
    check(plates.tryPlate(0, kCookedEggTag) == PlateResult::Ok,
          "case22 cooked egg placed for the valid second order");
    check(book.tryServe(0, plates) == OrderResult::Ok && book.score() == kFriedEggScore,
          "case22 only the valid second order is served");
    check(book.orderCount() == 0u, "case22 both egg orders are now consumed or expired");

    // ---- 23. 阶段 8：单料/多料订单时长 ----
    check(OrderSecondsForDish(DishId::FriedEgg) == 55.0f,
          "case23 single-ingredient order is 55 seconds");
    check(OrderSecondsForDish(DishId::BeefEggFriedRice) == 70.0f,
          "case23 multi-ingredient order is 70 seconds");

    std::printf("[summary] %d checks, %d failed\n", g_checks, g_failures);
    if (g_failures == 0) {
        std::printf("SELFCHECK PASS\n");
        return true;
    }
    std::printf("SELFCHECK FAIL: %d case(s) failed\n", g_failures);
    return false;
}

}  // namespace nmk
