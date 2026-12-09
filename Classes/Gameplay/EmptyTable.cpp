#include "Gameplay/EmptyTable.h"

namespace nmk
{
// 判断桌面是否没有食材
bool EmptyTable::IsEmpty() const
{
    return _slot.IsEmpty();
}

// 返回桌面食材 空桌返回 nullptr 只读
const Item* EmptyTable::Peek() const
{
    return _slot.Peek();
}

// 复制一份食材到桌面 失败时不改变桌面和调用方物品
FoodResult EmptyTable::Put(const Item& item)
{
    return _slot.Put(item);
}

// 取出桌面食材到空手接收方 失败时不改变双方物品
FoodResult EmptyTable::Take(Item& receiver)
{
    return _slot.Take(receiver);
}

// 清空桌面食材
void EmptyTable::Clear()
{
    _slot.Clear();
}
}
