//食材抽象基类 模板方法模式 基类写加工流程 子类提供数据
//食材一律放在FoodSlot里由unique_ptr持有
#pragma once
#include "Gameplay/FoodTypes.h"
namespace nmk
{
class FoodItem
{
public:
    virtual ~FoodItem() = default;
    //纯虚函数
    virtual IngredientId Id() const = 0;//食材种类
    virtual const char* Name() const = 0; //资源路径
    virtual float CookSeconds() const = 0; //变熟秒数
    virtual float BurnSeconds() const = 0; //烧焦秒数
    virtual bool RequiresCut() const = 0; //是否必须切
    //状态访问器 子类提供存储
    virtual CutState Cut() const = 0;
    virtual void SetCut(CutState v) = 0;
    virtual CookState Cook() const = 0;
    virtual void SetCook(CookState v) = 0;
    virtual float HeatSeconds() const = 0;
    virtual void SetHeatSeconds(float v) = 0;
    //加工逻辑
    //是否可食用 烧焦不可食用
    bool IsEdible() const { return Cook() != CookState::Burnt; }
    //能否放进加热工位 焦了不行 需要切配却还是整块的也不行
    bool CanHeat() const
    {
        if (!IsEdible())
        {
            return false;
        }
        if (RequiresCut() && Cut() == CutState::Whole)
        {
            return false;
        }
        return true;
    }
    //推进 dt 秒 onHeat 为 false 时不做任何事
    //累计受热不清零 因此半熟取出稍后回锅是合法操作
    void Tick(float dt, bool onHeat)
    {
        if (!onHeat || dt <= 0.0f)
        {
            return;
        }
        //焦是终态 不可逆
        if (Cook() == CookState::Burnt)
        {
            return;
        }
        SetHeatSeconds(HeatSeconds() + dt);
        const float total = HeatSeconds();
        //先判焦 再判熟
        if (total >= BurnSeconds())
        {
            SetCook(CookState::Burnt);
        }
        else if (total >= CookSeconds())
        {
            SetCook(CookState::Cooked);
        }
    }
protected:
    //为子类提供protected的默认构造 避免外部构造
    FoodItem() = default;
};
}
