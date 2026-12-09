#pragma once
#include "Gameplay/FoodSlot.h"

namespace nmk
{
// 空桌 保存一件食材 支持放入 取出和只读查看
class EmptyTable
{
public:
    // 判断桌面是否没有食材
    bool IsEmpty() const;

    // 返回桌面食材 空桌返回 nullptr 只读
    const Item* Peek() const;

    // 复制一份食材到桌面 失败时不改变桌面和调用方物品
    FoodResult Put(const Item& item);

    // 取出桌面食材到空手接收方 失败时不改变双方物品
    FoodResult Take(Item& receiver);

    // 清空桌面食材
    void Clear();

private:
    FoodSlot _slot; // 桌面食材槽位
};
}
