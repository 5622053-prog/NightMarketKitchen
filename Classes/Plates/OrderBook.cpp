// Classes/Plates/OrderBook.cpp
// 阶段 4：多菜订单、每单独立倒计时、超时移除实现。

#include "OrderBook.h"

#include <algorithm>
#include <cmath>

#include "ScoreRules.h"

namespace nmk {
namespace {

// 判断时间值是否是可用于倒计时的有限正数
bool IsPositiveFinite(float value) {
    return value > 0.0f && std::isfinite(value);
}

}  // namespace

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
        case OrderResult::OrderExpired:    return "OrderExpired";
    }
    return "Unknown";
}

float OrderSecondsForDish(DishId dish) {
    switch (dish) {
        case DishId::FriedEgg:
        case DishId::FriedRice:
        case DishId::GrilledPepper:
        case DishId::GrilledMushroom:
            return 55.0f;
        case DishId::EggFriedRice:
        case DishId::BeefFriedRice:
        case DishId::BeefEggFriedRice:
        case DishId::PepperBeefSkewer:
        case DishId::MushroomBeefSkewer:
            return 70.0f;
        default:
            return kDefaultOrderSeconds;
    }
}

void OrderBook::reset() {
    orders_.clear();
    score_ = 0;
    nextOrderId_ = 1;
}

void OrderBook::setMaxOrders(std::size_t maxOrders) {
    if (maxOrders > 0) {
        maxOrders_ = maxOrders;
    }
}

bool OrderBook::addOrder(DishId dish, float timeLimitSeconds) {
    if (orders_.size() >= maxOrders_) {
        return false;
    }
    if (dish == DishId::None) {
        return false;
    }

    const int points = ScoreForDish(dish);
    if (points <= 0) {
        return false;  // 阶段 5 串串等暂未定价的菜不接单
    }

    const float timeLimit = IsPositiveFinite(timeLimitSeconds)
                                ? timeLimitSeconds
                                : kDefaultOrderSeconds;

    Order order;
    order.id = nextOrderId_++;
    order.dish = dish;
    order.targetTag = MakeTag(dish, CookState::Cooked);
    order.points = points;
    order.remaining = timeLimit;
    order.timeLimit = timeLimit;
    orders_.push_back(order);
    return true;
}

void OrderBook::addFriedEggOrder() {
    addOrder(DishId::FriedEgg);
}

void OrderBook::update(float dt) {
    if (!IsPositiveFinite(dt)) {
        return;  // 暂停/结束：不推进，也不移除已到期订单
    }

    for (Order& order : orders_) {
        order.remaining -= dt;
        if (order.remaining < 0.0f) {
            order.remaining = 0.0f;
        }
    }

    orders_.erase(
        std::remove_if(orders_.begin(), orders_.end(),
                       [](const Order& order) { return order.remaining <= 0.0f; }),
        orders_.end());
}

bool OrderBook::hasOrder() const {
    return !orders_.empty();
}

bool OrderBook::hasValidOrder() const {
    for (const Order& order : orders_) {
        if (order.remaining > 0.0f) {
            return true;
        }
    }
    return false;
}

std::size_t OrderBook::orderCount() const {
    return orders_.size();
}

FoodTag OrderBook::targetTag() const {
    for (const Order& order : orders_) {
        if (order.remaining > 0.0f) {
            return order.targetTag;
        }
    }
    return kEmptyFoodTag;
}

int OrderBook::score() const {
    return score_;
}

std::uint32_t OrderBook::orderIdAt(std::size_t index) const {
    return index < orders_.size() ? orders_[index].id : 0u;
}

DishId OrderBook::orderDishAt(std::size_t index) const {
    return index < orders_.size() ? orders_[index].dish : DishId::None;
}

FoodTag OrderBook::orderTagAt(std::size_t index) const {
    return index < orders_.size() ? orders_[index].targetTag : kEmptyFoodTag;
}

float OrderBook::orderRemainingAt(std::size_t index) const {
    return index < orders_.size() ? orders_[index].remaining : 0.0f;
}

float OrderBook::orderTimeLimitAt(std::size_t index) const {
    return index < orders_.size() ? orders_[index].timeLimit : 0.0f;
}

bool OrderBook::orderValidAt(std::size_t index) const {
    return index < orders_.size() && orders_[index].remaining > 0.0f;
}

OrderResult OrderBook::tryServe(PlateId id, PlateSystem& plates) {
    // 1. 没有任何有效订单（空，或全部已过期）时，先拒绝
    if (!hasValidOrder()) {
        return OrderResult::NoOrder;
    }

    // 2. 盘号必须有效
    if (!plates.isValidId(id)) {
        return OrderResult::InvalidPlate;
    }

    // 3. 只有"装了菜"的盘能交
    if (plates.state(id) != PlateState::Loaded) {
        return OrderResult::PlateNotLoaded;
    }

    // 4. 阶段 4 仍按单件成品菜号匹配；双拼两件在这里拒绝
    if (plates.itemCount(id) != 1u) {
        return OrderResult::WrongItemCount;
    }

    const FoodTag tag = plates.item(id, 0);

    // 5. 熟度先判，给出具体原因
    const CookState cook = TagCook(tag);
    if (cook == CookState::Raw) {
        return OrderResult::Undercooked;
    }
    if (cook == CookState::Burnt) {
        return OrderResult::Burnt;
    }

    // 6. 找最早创建且未过期的同菜订单；同时记录是否存在"同菜但已过期"
    std::size_t matchedIndex = orders_.size();
    bool sawExpiredMatch = false;
    for (std::size_t i = 0; i < orders_.size(); ++i) {
        const Order& order = orders_[i];
        if (order.targetTag != tag) {
            continue;
        }
        if (order.remaining <= 0.0f) {
            sawExpiredMatch = true;
            continue;
        }
        matchedIndex = i;
        break;
    }

    if (matchedIndex == orders_.size()) {
        return sawExpiredMatch ? OrderResult::OrderExpired : OrderResult::WrongDish;
    }

    // 7. 全部核对通过，才真正消耗盘子并结算
    FoodTag served = kEmptyFoodTag;
    if (plates.tryServe(id, &served) != PlateResult::Ok) {
        return OrderResult::PlateRejected;
    }

    score_ += orders_[matchedIndex].points;
    orders_.erase(orders_.begin() + static_cast<std::ptrdiff_t>(matchedIndex));
    return OrderResult::Ok;
}

}  // namespace nmk
