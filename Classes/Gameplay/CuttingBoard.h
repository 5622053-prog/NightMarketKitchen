#pragma once
#include "Gameplay/FoodSlot.h"

namespace nmk
{
// 一次放一份需要切配的食材（牛肉或香菇）的切配台 按住切配键推进切配进度
class CuttingBoard
{
public:
    // 判断切配台是否为空
    bool IsEmpty() const;

    // 返回台上食材 空台返回 nullptr 只读
    const Item* Peek() const;

    // 判断台上的食材是否已经切好
    bool IsCut() const;

    // 返回切配进度 0 到 1 空台返回 0
    float CutProgress() const;

    // 放一份需要切配的食材（牛肉或香菇） 失败时不改变台面和调用方物品
    FoodResult Put(const Item& item);

    // 按 dt 秒推进切配 cuttingHeld 表示玩家是否按住切配键 默认不切
    void Update(float dt, bool cuttingHeld = false);

    // 取出台上食材到空手接收方 失败时不改变双方物品
    FoodResult Take(Item& receiver);

    // 清空切配台
    void Clear();

private:
    FoodSlot _slot;           // 台上食材槽位
    float _cutSeconds = 0.0f; // 已切配秒数
};
}
