//玩家手里和每个工位持有 确定是否持有食材和食材种类

//用unique_ptr表达槽位独占拥有这份食材，取出时所有权随之转移。
#pragma once
#include "Gameplay/FoodItem.h"
#include <memory>
#include <utility>
namespace nmk
{
class FoodSlot
{
private:
    std::unique_ptr<FoodItem> _item; // 独占持有；为空表示没有食材
public:
    FoodSlot() = default;
    //禁止拷贝
    FoodSlot(const FoodSlot&) = delete;
    FoodSlot& operator=(const FoodSlot&) = delete;
    FoodSlot(FoodSlot&&) noexcept = default;
    FoodSlot& operator=(FoodSlot&&) noexcept = default;
    //读取是否空或持有
    bool IsEmpty() const { return _item == nullptr; }
    bool IsOccupied() const { return _item != nullptr; }
    //读取持有物
    //注意要使用前先IsOccupied()为true
    const FoodItem& Item() const { return *_item; }
    FoodItem& Item() { return *_item; }
    //放入一份食材（所有权移入槽位）
    //成功：槽位变为占用
    //失败：槽位已占用或传入空指针，原有内容完全不变
    bool Put(std::unique_ptr<FoodItem> item)
    {
        if (_item != nullptr || item == nullptr)
        {
            return false;
        }
        _item = std::move(item);
        return true;
    }
    //调用slot.Take()后一定要承接否则食材丢失
    std::unique_ptr<FoodItem> Take()
    {
        return std::move(_item);
    }
    //清空
    void Clear()
    {
        _item.reset();
    }
};
}
