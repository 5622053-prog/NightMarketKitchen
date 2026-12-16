#pragma once
#include "Gameplay/FoodSlot.h"
#include "Gameplay/GrillStation.h"

namespace nmk
{
// 最多同时加工三份食材的锅 锅内内容统一用 Piece 的 1 到 3 件表示
// 第二关通过 SetGrillMode 切换为炭烤位：只收青椒/香菇/牛肉，最多两件。
class FryingPan
{
public:
    // 切换炒锅/炭烤位模式。切换时清空内容，避免跨关残留。
    void SetGrillMode(bool enabled);

    // 当前是否为炭烤位模式
    bool IsGrillMode() const;
    // 判断锅内是否没有食材
    bool IsEmpty() const;

    // 返回锅内食材 空锅返回 nullptr 只读
    const Item* Peek() const;

    // 返回锅内食材件数 空锅返回 0
    int Count() const;

    // 返回整锅最慢一份食材的生到熟进度 空锅返回 0
    float CookProgress() const;

    // 返回第 index 份食材的生到熟进度 越界返回 0
    float CookProgress(int index) const;

    // 判断锅内每一份食材是否都已熟且未焦
    bool AllCooked() const;

    // 判断锅内是否有烧焦食材
    bool HasBurnt() const;

    // 追加一件或一组食材 未完成组合可带熟料回锅 失败时不改变双方物品
    FoodResult Put(const Item& item);

    // 按 dt 秒推进锅内每一份食材的受热状态
    void Update(float dt);

    // 取出锅内全部食材到空手接收方 失败时不改变双方物品
    FoodResult Take(Item& receiver);

    // 清空锅内食材
    void Clear();

private:
    FoodSlot _slot; // 炒锅食材槽位 Piece 的 1 到 3 件
    bool _grillMode = false; // 第二关为 true，使用双件烤位规则
    GrillStation _grill; // 炭烤位模式下实际使用的加工状态
};
}
