// Classes/Plates/RecipeBook.h
// 炒饭与炭烤菜的配方匹配（订单模块）
//
// 依据：最终要求/夜市游戏_第四阶段三天工作方针.pdf 第 2、3 页
//   C：新建 RecipeBook，五菜精确匹配，缺料/错料/焦料拒绝，加入顺序不敏感；
//      装盘路径调用 C 的配方函数，避免 B、C 各维护一份配方。
//
// 输入约定（与 B 的第一天接口）：
//   - 一个 Item，kind 为 Piece 或 Dish，count 为 1~3；
//   - parts 里每件是一份“已加工好”的原料；Piece 通常是单件，Dish 可带 1~3 件原料；
//   - 如果 kind 是 Dish 且 dish 已填，dish 必须与 parts 匹配出的菜号一致，否则拒绝；
//   - 盘中拼盘由同一烤位加工，仍用 Piece 或 Dish；
//   - 原料支持 Rice、Egg、Beef、Pepper、Mushroom；
//   - 所有原料必须 Cooked；Raw / Burnt 一律拒绝；
//   - 牛肉和香菇必须已切；其他食材的切配状态由加工位处理；
//   - parts 的先后顺序不影响结果；同一原料重复出现算多料。
//
// 本文件只回答“这份原料组合是什么菜”，不扣订单、不算分、不改盘子。
// 分值由 ScoreRules 管，订单由 OrderBook 管。

#ifndef NIGHTMARKETKITCHEN_PLATES_RECIPEBOOK_H
#define NIGHTMARKETKITCHEN_PLATES_RECIPEBOOK_H

#include <cstdint>

#include "Gameplay/FoodTypes.h"

namespace nmk {

// 配方匹配的失败原因；Ok 时 dish 才有值
enum class RecipeResult : std::uint8_t {
    Ok = 0,
    Empty,               // 没有原料
    WrongForm,           // 形态不对（例如 Skewer）
    TooManyIngredients,  // 超过 3 件
    UnknownIngredient,   // 未知原料编号
    RawIngredient,       // 有原料没熟
    BurntIngredient,     // 有原料烧焦
    BeefNotCut,          // 牛肉没有切
    DishMismatch,        // Dish 的 dish 字段与 parts 不一致
    MissingIngredient,   // 是某道菜的子集，缺料
    ExtraIngredient,     // 重复/超量
    NoMatchingDish,      // 不属于任何一道菜
    // === [本步新增：第五阶段] begin ===
    MushroomNotCut,      // 香菇没有切
    // === [本步新增：第五阶段] end ===
};

struct RecipeMatch {
    DishId dish = DishId::None;
    RecipeResult result = RecipeResult::Empty;
};

// 详细匹配：返回菜号和失败原因
RecipeMatch CheckRecipe(const Item& ingredients);

// 只返回菜号：完全匹配返回具体 DishId，否则返回 DishId::None
DishId MatchRecipe(const Item& ingredients);

// 日志/调试用；不拼中文
const char* ToString(RecipeResult result);

}  // namespace nmk

#endif  // NIGHTMARKETKITCHEN_PLATES_RECIPEBOOK_H
