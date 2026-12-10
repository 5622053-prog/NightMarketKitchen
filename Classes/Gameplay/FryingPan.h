#pragma once
#include "Gameplay/FoodSlot.h"

namespace nmk
{
// 一次只加工一份整块鸡蛋的锅
class FryingPan
{
public:
    // 判断锅内是否没有食材
    bool IsEmpty() const;

    // 返回锅内食材 空锅返回 nullptr 只读
    const Item* Peek() const;

    // 返回从生到熟的进度 空锅返回 0 成熟或烧焦返回 1
    float CookProgress() const;

    // 复制一份整块生鸡蛋入锅 失败时不改变锅内和调用方物品
    FoodResult Put(const Item& item);

    // 按 dt 秒推进锅内食材的受热状态
    void Update(float dt);

    // 取出锅内食材到空手接收方 失败时不改变双方物品
    FoodResult Take(Item& receiver);

    // 清空锅内食材
    void Clear();

private:
    FoodSlot _slot; // 锅内食材槽位
};
}
