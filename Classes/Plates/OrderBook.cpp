// Classes/Plates/OrderBook.cpp
// 阶段 3：煎蛋订单与交单核对实现。

#include "OrderBook.h"

#include <algorithm>

#include "ScoreRules.h"

namespace nmk {

const char* ToString(OrderResult result) {
    switch (result) {
        case OrderResult::Ok:              return "Ok";
        case OrderResult::NoOrder:         return "NoOrder";
        case OrderResult::InvalidPlate:    return "InvalidPlate";
        case OrderResult::PlateNotLoaded:  return "PlateNotLoaded";
        case OrderResult::WrongItemCount:  return "WrongItemCount";
        case OrderResult::WrongDish:       return "WrongDish";
        case OrderResult::Undercooked:     return "Undercooked";
        case OrderResult::Burnt:           return "Burnt";
        case OrderResult::PlateRejected:   return "PlateRejected";
    }
    return "Unknown";
}

void OrderBook::reset() {
    orders_.clear();
    score_ = 0;
}

void OrderBook::addFriedEggOrder() {
    Order order;
    order.targetTag = MakeTag(DishId::FriedEgg, CookState::Cooked);
    order.points = ScoreForDish(DishId::FriedEgg);
    orders_.push_back(order);
}

bool OrderBook::hasOrder() const {
    return !orders_.empty();
}

std::size_t OrderBook::orderCount() const {
    return orders_.size();
}

FoodTag OrderBook::targetTag() const {
    return orders_.empty() ? kEmptyFoodTag : orders_.front().targetTag;
}

int OrderBook::score() const {
    return score_;
}

OrderResult OrderBook::tryServe(PlateId id, PlateSystem& plates) {
    // 1. 没有订单，什么都不用查
    if (orders_.empty()) {
        return OrderResult::NoOrder;
    }

    // 2. 盘号必须有效；越界不能碰
    if (!plates.isValidId(id)) {
        return OrderResult::InvalidPlate;
    }

    // 3. 只有"装了菜"的盘能交：空盘、已交过、脏盘、洗盘中都在这里被拒
    if (plates.state(id) != PlateState::Loaded) {
        return OrderResult::PlateNotLoaded;
    }

    // 4. 阶段 3 的订单都是单件菜；双拼两件会被这里拦下
    if (plates.itemCount(id) != 1u) {
        return OrderResult::WrongItemCount;
    }

    const FoodTag tag = plates.item(id, 0);

    // 5. 熟度先判：生的、焦的都要给出具体原因（不依赖是哪道菜）
    const CookState cook = TagCook(tag);
    if (cook == CookState::Raw) {
        return OrderResult::Undercooked;
    }
    if (cook == CookState::Burnt) {
        return OrderResult::Burnt;
    }

    // 6. 找一张目标内容完全一致的订单（多张订单时取最早一张）。
    // 这里不写死煎蛋：阶段 4 加炒饭、蛋炒饭时，只要订单的 targetTag 对得上就能交。
    const auto it = std::find_if(
        orders_.begin(), orders_.end(),
        [tag](const Order& order) { return order.targetTag == tag; });
    if (it == orders_.end()) {
        return OrderResult::WrongDish;  // 盘里这份内容没有任何订单要
    }

    // 7. 全部核对通过，才真正消耗盘子并结算
    const std::size_t index = static_cast<std::size_t>(it - orders_.begin());
    FoodTag served = kEmptyFoodTag;
    if (plates.tryServe(id, &served) != PlateResult::Ok) {
        return OrderResult::PlateRejected;  // 核对后状态被改属于异常，保持不加分
    }

    score_ += orders_[index].points;
    orders_.erase(orders_.begin() + static_cast<std::ptrdiff_t>(index));
    return OrderResult::Ok;
}

}  // namespace nmk
