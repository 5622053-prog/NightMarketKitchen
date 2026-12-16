#pragma once
#include "Gameplay/FoodSlot.h"

namespace nmk
{
// 第二关的单个烤位 最多同时放两件食材
// 青椒免切 香菇和牛肉必须先切 两件食材各自独立受热
class GrillStation
{
public:
    // 判断烤位是否为空
    bool IsEmpty() const;

    // 返回烤位上的食材 空烤位返回 nullptr 只读
    const Item* Peek() const;

    // 返回烤位上的食材件数 空烤位返回 0
    int Count() const;

    // 返回整炉最慢一份食材的生到熟进度 空烤位返回 0
    float CookProgress() const;

    // 返回第 index 份食材的生到熟进度 越界返回 0
    float CookProgress(int index) const;

    // 判断每一份食材是否都已熟且未焦
    bool AllCooked() const;

    // 判断是否有食材已经烧焦
    bool HasBurnt() const;

    // 放入单件生料或未完成的两件组合 失败时不改变烤位和调用方物品
    // 满炉复用 A/C 已有的 FoodResult::WokFull，不扩展共享枚举。
    FoodResult Put(const Item& item);

    // 按 dt 秒推进每一份食材的受热状态
    void Update(float dt);

    // 一次取出烤位上的全部食材到空手接收方 失败时不改变双方物品
    FoodResult Take(Item& receiver);

    // 清空烤位并丢弃内容
    void Clear();

private:
    FoodSlot _slot; // 烤位内容 空烤位用 Item::Kind::None 表示
};
}
