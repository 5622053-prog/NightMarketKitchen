//米饭 状态和参数都在本类 加工流程继承自 FoodItem::Tick()
#pragma once
#include "Gameplay/FoodItem.h"
namespace nmk
{
class Rice : public FoodItem
{
private:
    //米饭自己的状态
    CutState _cut = CutState::Whole;
    CookState _cook = CookState::Raw;
    float _heat = 0.0f;
public:
    //身份
    IngredientId Id() const override { return IngredientId::Rice; }
    const char* Name() const override { return "rice"; }
    //加工参数
    static constexpr float kCookSeconds = 3.0f; // 由生变熟所需累计秒数
    static constexpr float kBurnSeconds = 8.0f; // 烧焦所需累计秒数
    static constexpr bool kRequiresCut = false; // 不需要切 直接下锅
    float CookSeconds() const override { return kCookSeconds; }
    float BurnSeconds() const override { return kBurnSeconds; }
    bool RequiresCut() const override { return kRequiresCut; }
    //状态访问器
    CutState Cut() const override { return _cut; }
    void SetCut(CutState v) override { _cut = v; }
    CookState Cook() const override { return _cook; }
    void SetCook(CookState v) override { _cook = v; }
    float HeatSeconds() const override { return _heat; }
    void SetHeatSeconds(float v) override { _heat = v; }
};
//编译期检查
static_assert(Rice::kCookSeconds > 0.0f, "米饭变熟时间必须为正");
static_assert(Rice::kBurnSeconds > Rice::kCookSeconds, "米饭 烧焦时间必须大于变熟时间");
} // namespace nmk
