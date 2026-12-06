#pragma once
#include "Gameplay/FoodTypes.h"

namespace nmk
{
// 存放一件物品的槽位 空槽用 Item::Kind::None 表示
class FoodSlot
{
public:
    // 判断槽位是否为空
    bool IsEmpty() const { return _item.IsEmpty(); }

    // 判断槽位是否已有物品
    bool IsOccupied() const { return !_item.IsEmpty(); }

    // 返回槽内物品 空槽返回 nullptr 只读
    const Item* Peek() const { return _item.IsEmpty() ? nullptr : &_item; }

    // 返回槽内物品 空槽返回 nullptr 可修改
    Item* Peek() { return _item.IsEmpty() ? nullptr : &_item; }

    // 放入一件物品 成功返回 Ok 槽内已有物品返回 SlotOccupied 传入空物品返回 NoItemToPut
    FoodResult Put(const Item& item)
    {
        if (item.IsEmpty())
        {
            return FoodResult::NoItemToPut;
        }
        if (!_item.IsEmpty())
        {
            return FoodResult::SlotOccupied;
        }
        _item = item;
        return FoodResult::Ok;
    }

    // 取出一件物品 成功返回 Ok 槽为空返回 SlotEmpty out 已有物品返回 ReceiverOccupied
    FoodResult Take(Item& out)
    {
        if (_item.IsEmpty())
        {
            return FoodResult::SlotEmpty;
        }
        if (!out.IsEmpty())
        {
            return FoodResult::ReceiverOccupied;
        }
        out = _item;
        _item = Item{};
        return FoodResult::Ok;
    }

    // 清空槽位并丢弃内容
    void Clear() { _item = Item{}; }

private:
    Item _item; // 槽位内容 kind 为 None 表示空
};
}
