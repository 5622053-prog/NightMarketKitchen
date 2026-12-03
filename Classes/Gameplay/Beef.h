//牛肉 状态和参数都在本类 加工流程继承自 FoodItem::Tick()
#pragma once
#include "Gameplay/FoodItem.h"
namespace nmk
{
class Beef : public FoodItem
{
private:
    //牛肉自己的状态
    CutState _cut = CutState::Whole;
    CookState _cook = CookState::Raw;
    float _heat = 0.0f;
public:
    //身份
    IngredientId Id() const override { return IngredientId::Beef; }
    const char* Name() const override { return "beef"; }
    //加工参数
    static constexpr float kCookSeconds = 4.0f; // 由生变熟所需累计秒数
    static constexpr float kBurnSeconds = 9.0f; // 烧焦所需累计秒数
    static constexpr bool kRequiresCut = true; // 必须先在砧板切配 整块不得下锅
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
static_assert(Beef::kCookSeconds > 0.0f, "牛肉变熟时间必须为正");
static_assert(Beef::kBurnSeconds > Beef::kCookSeconds, "牛肉烧焦时间必须大于变熟时间");
}
