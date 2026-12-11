// Classes/Plates/OrderSelfCheck.cpp
// 阶段 3 自检：煎蛋订单、非法交单、加分仅一次、回收洗盘同盘再用。
//
// 依据：最终要求/夜市游戏_第三阶段三人开发与验收任务单.pdf 第 2 页 C ②
//   「写出覆盖 正确交单 → 加分仅一次 → 原盘变脏 → 水槽按住 F 洗净 → 同盘再用 的自检」

#include "OrderSelfCheck.h"

#include <cstdio>

#include "OrderBook.h"
#include "PlateSystem.h"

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
    check(book.score() == 1, "case8 score becomes 1");
    check(book.orderCount() == 1u, "case8 one order left");
    check(plates.state(0) == PlateState::AwaitingReturn && plates.itemCount(0) == 0u,
          "case8 plate awaits return and holds nothing");
    check(book.targetTag() == kCookedEggTag,
          "case8 the remaining order is still a cooked fried egg");

    // ---- 9. 同一只盘再交：拒绝，分数不重复 ----
    check(book.tryServe(0, plates) == OrderResult::PlateNotLoaded,
          "case9 the same plate cannot be served twice");
    check(book.score() == 1 && book.orderCount() == 1u,
          "case9 failed second serve keeps score and order");

    // ---- 10. 第二只盘交第二张订单，分数变 2 ----
    check(plates.tryPlate(1, kCookedEggTag) == PlateResult::Ok, "case10 cooked egg put on plate 1");
    check(book.tryServe(1, plates) == OrderResult::Ok, "case10 second order served");
    check(book.score() == 2 && book.orderCount() == 0u, "case10 score is 2 and no order left");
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
    check(book.orderCount() == 1u && book.score() == 2, "case11 a new order is queued");
    check(plates.tryPlate(0, kCookedEggTag) == PlateResult::Ok,
          "case11 the same plate takes a new fried egg");
    check(book.tryServe(0, plates) == OrderResult::Ok && book.score() == 3,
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

}  // namespace nmk
