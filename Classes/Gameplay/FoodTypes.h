#pragma once
#include <cstdint>

namespace nmk
{
// 食材种类
enum class IngredientId
{
    Rice = 0,
    Egg,
    Beef,
    Pepper,
    Mushroom
};

// 食材种类总数 用于遍历参数表
constexpr int kIngredientCount = 5;

// 切配状态
enum class CutState
{
    Whole = 0,
    Cuted
};

// 加热程度 焦是终态不可逆
enum class CookState
{
    Raw = 0,
    Cooked,
    Burnt
};

// 一件食材的完整状态 可随意拷贝
struct FoodPiece
{
    IngredientId id = IngredientId::Rice;
    CutState cut = CutState::Whole;
    CookState cook = CookState::Raw;
    float heatSeconds = 0.0f; // 累计受热秒数 烧焦后不再增长
};

// 判断两件食材的字段是否完全一致
inline bool operator==(const FoodPiece& a, const FoodPiece& b)
{
    return a.id == b.id && a.cut == b.cut && a.cook == b.cook && a.heatSeconds == b.heatSeconds;
}

// 判断两件食材是否有任一字段不同
inline bool operator!=(const FoodPiece& a, const FoodPiece& b)
{
    return !(a == b);
}

// 菜品编号 0 保留给盘里没菜
enum class DishId
{
    None = 0,
    FriedEgg = 1,
    FriedRice,
    EggFriedRice,
    BeefFriedRice,
    BeefEggFriedRice,
    GrilledPepper,
    PepperBeefSkewer,
    MushroomBeefSkewer,
    GrilledMushroom,
    // === [本步新增：持盘取菜和焦食装盘] begin ===
    BurntFood           // 一份焦食，只用于装盘与清理。
    // === [本步新增：持盘取菜和焦食装盘] end ===
};

// 交给盘子系统的食物编号 与 C 的 PlateSystem.h 一致
using FoodTag = std::uint32_t;

// 盘里没菜时使用的编号 必须为 0 C 用 FoodTag{} 判断
constexpr FoodTag kEmptyFoodTag = 0;

// 把菜品和熟度编码成盘子系统用的编号 dish 为 None 时返回 kEmptyFoodTag
inline FoodTag MakeTag(DishId dish, CookState cook)
{
    if (dish == DishId::None)
    {
        return kEmptyFoodTag;
    }
    return (static_cast<FoodTag>(dish) << 8) | static_cast<FoodTag>(cook);
}

// 从编号取回菜品
inline DishId TagDish(FoodTag tag)
{
    return static_cast<DishId>(tag >> 8);
}

// 从编号取回熟度
inline CookState TagCook(FoodTag tag)
{
    return static_cast<CookState>(tag & 0xFF);
}

// 玩家手里或工位台面上的一件东西
struct Item
{
    // 物品形态
    enum class Kind
    {
        None = 0,
        Piece,
        Skewer,
        Dish
    };

    Kind kind = Kind::None;
    int count = 0;              // 有效件数 Piece 为 1 到 3（锅中多原料）Skewer 为 2 Dish 为 1 到 3
    FoodPiece parts[3] = {};    // 食材内容 只用前 count 件
    DishId dish = DishId::None; // 成菜编号 仅 Dish 形态有效

    // 判断是不是空物品
    bool IsEmpty() const { return kind == Kind::None; }
};

// 判断两个物品的所有字段是否完全一致
inline bool operator==(const Item& a, const Item& b)
{
    if (a.kind != b.kind || a.count != b.count || a.dish != b.dish)
    {
        return false;
    }
    for (int i = 0; i < 3; i++)
    {
        if (a.parts[i] != b.parts[i])
        {
            return false;
        }
    }
    return true;
}

// 判断两个物品是否有任一字段不同
inline bool operator!=(const Item& a, const Item& b)
{
    return !(a == b);
}

// 食材操作结果 只有 Ok 会改变物品或槽位内容
enum class FoodResult
{
    Ok = 0,
    SlotOccupied,
    SlotEmpty,
    NoItemToPut,
    ReceiverOccupied,
    InvalidFood,
    NotReadyToPlate,
    BurntFood,
    WokFull,
    DuplicateIngredient
};

// 返回结果的英文名 供日志使用
inline const char* ToString(FoodResult result)
{
    switch (result)
    {
    case FoodResult::Ok:
        return "Ok";
    case FoodResult::SlotOccupied:
        return "SlotOccupied";
    case FoodResult::SlotEmpty:
        return "SlotEmpty";
    case FoodResult::NoItemToPut:
        return "NoItemToPut";
    case FoodResult::ReceiverOccupied:
        return "ReceiverOccupied";
    case FoodResult::InvalidFood:
        return "InvalidFood";
    case FoodResult::NotReadyToPlate:
        return "NotReadyToPlate";
    case FoodResult::BurntFood:
        return "BurntFood";
    case FoodResult::WokFull:
        return "WokFull";
    case FoodResult::DuplicateIngredient:
        return "DuplicateIngredient";
    }
    return "Unknown";
}
}
