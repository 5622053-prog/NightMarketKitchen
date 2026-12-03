//食材数据类型
#pragma once
namespace nmk
{
//食材种类
enum class IngredientId
{
    Rice = 0, // 米饭
    Egg, // 鸡蛋
    Beef // 牛肉
};
//切配状态 除牛肉其余食材始终是Whole
enum class CutState
{
    Whole = 0, // 整块 不能直接下锅
    Cuted // 已切好
};
//加热程度
enum class CookState
{
    Raw = 0, // 生
    Cooked, // 熟
    Burnt // 焦
};
}
