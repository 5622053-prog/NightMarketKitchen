// Classes/Plates/RecipeBook.cpp
// 炒饭与炭烤菜的配方匹配实现。
//
// 五道菜（每种原料各一件）：
//   煎蛋        = Egg
//   炒饭        = Rice
//   蛋炒饭      = Rice + Egg
//   牛肉炒饭    = Rice + Beef(切好)
//   牛肉蛋炒饭  = Rice + Egg + Beef(切好)
//
// 匹配前先做统一校验：形态、件数、生熟、焦、牛肉和香菇是否切；
// 全部合格后再按原料集合比对，顺序不参与判断。

#include "RecipeBook.h"

namespace nmk {
namespace {

// === [本步新增：第五阶段] begin ===
struct Counts {
    int rice = 0;
    int egg = 0;
    int beef = 0;
    int pepper = 0;
    int mushroom = 0;
};

struct RecipeDef {
    DishId dish;
    int rice;
    int egg;
    int beef;
    int pepper = 0;
    int mushroom = 0;
};

// 原料顺序不影响匹配结果。
const RecipeDef kRecipes[] = {
    {DishId::FriedEgg, 0, 1, 0},
    {DishId::FriedRice, 1, 0, 0},
    {DishId::EggFriedRice, 1, 1, 0},
    {DishId::BeefFriedRice, 1, 0, 1},
    {DishId::BeefEggFriedRice, 1, 1, 1},
    {DishId::GrilledPepper, 0, 0, 0, 1, 0},
    {DishId::GrilledMushroom, 0, 0, 0, 0, 1},
    {DishId::PepperBeefSkewer, 0, 0, 1, 1, 0},
    {DishId::MushroomBeefSkewer, 0, 0, 1, 0, 1},
};

RecipeMatch MakeResult(DishId dish, RecipeResult result) {
    RecipeMatch match;
    match.dish = dish;
    match.result = result;
    return match;
}

// 把一件合格原料计入统计；未知原料返回 false
bool AddIngredient(Counts& counts, IngredientId id) {
    switch (id) {
        case IngredientId::Rice:
            ++counts.rice;
            return true;
        case IngredientId::Egg:
            ++counts.egg;
            return true;
        case IngredientId::Beef:
            ++counts.beef;
            return true;
        case IngredientId::Pepper:
            ++counts.pepper;
            return true;
        case IngredientId::Mushroom:
            ++counts.mushroom;
            return true;
        default:
            return false;
    }
}

// === [本步新增：第五阶段] end ===
}  // namespace

const char* ToString(RecipeResult result) {
    switch (result) {
        case RecipeResult::Ok:                 return "Ok";
        case RecipeResult::Empty:              return "Empty";
        case RecipeResult::WrongForm:          return "WrongForm";
        case RecipeResult::TooManyIngredients: return "TooManyIngredients";
        case RecipeResult::UnknownIngredient:  return "UnknownIngredient";
        case RecipeResult::RawIngredient:      return "RawIngredient";
        case RecipeResult::BurntIngredient:    return "BurntIngredient";
        case RecipeResult::MushroomNotCut:     return "MushroomNotCut";
        case RecipeResult::BeefNotCut:         return "BeefNotCut";
        case RecipeResult::DishMismatch:       return "DishMismatch";
        case RecipeResult::MissingIngredient:  return "MissingIngredient";
        case RecipeResult::ExtraIngredient:    return "ExtraIngredient";
        case RecipeResult::NoMatchingDish:     return "NoMatchingDish";
    }
    return "Unknown";
}

RecipeMatch CheckRecipe(const Item& ingredients) {
    // 1. 形态与件数：只接受一锅/一盘加工好的 Piece，1~3 件
    if (ingredients.IsEmpty() || ingredients.count <= 0) {
        return MakeResult(DishId::None, RecipeResult::Empty);
    }
    if (ingredients.kind != Item::Kind::Piece &&
        ingredients.kind != Item::Kind::Dish) {
        return MakeResult(DishId::None, RecipeResult::WrongForm);
    }
    if (ingredients.count > 3) {
        return MakeResult(DishId::None, RecipeResult::TooManyIngredients);
    }

    // 2. 逐件校验：未知原料、生、焦、牛肉未切
    Counts counts;
    for (int i = 0; i < ingredients.count; ++i) {
        const FoodPiece& piece = ingredients.parts[i];

        if (!AddIngredient(counts, piece.id)) {
            return MakeResult(DishId::None, RecipeResult::UnknownIngredient);
        }
        if (piece.cook == CookState::Burnt) {
            return MakeResult(DishId::None, RecipeResult::BurntIngredient);
        }
        if (piece.cook != CookState::Cooked) {
            return MakeResult(DishId::None, RecipeResult::RawIngredient);
        }
        if (piece.id == IngredientId::Beef && piece.cut != CutState::Cuted) {
            return MakeResult(DishId::None, RecipeResult::BeefNotCut);
        }
        // === [本步新增：第五阶段] begin ===
        if (piece.id == IngredientId::Mushroom && piece.cut != CutState::Cuted) {
            return MakeResult(DishId::None, RecipeResult::MushroomNotCut);
        }
        if (counts.rice > 1 || counts.egg > 1 || counts.beef > 1 ||
            counts.pepper > 1 || counts.mushroom > 1)
        // === [本步新增：第五阶段] end ===
        {
            return MakeResult(DishId::None, RecipeResult::ExtraIngredient);
        }
    }

    // 3. 精确匹配完整的一份菜
    for (const RecipeDef& recipe : kRecipes) {
        if (counts.rice == recipe.rice &&
            counts.egg == recipe.egg &&
            counts.beef == recipe.beef &&
            counts.pepper == recipe.pepper &&
            counts.mushroom == recipe.mushroom) {
            if (ingredients.kind == Item::Kind::Dish &&
                ingredients.dish != DishId::None &&
                ingredients.dish != recipe.dish) {
                return MakeResult(DishId::None, RecipeResult::DishMismatch);
            }
            return MakeResult(recipe.dish, RecipeResult::Ok);
        }
    }

    // 4. 没匹配上：能当作某道菜的子集就算缺料，否则算多料/无对应菜
    for (const RecipeDef& recipe : kRecipes) {
        if (counts.rice <= recipe.rice &&
            counts.egg <= recipe.egg &&
            counts.beef <= recipe.beef &&
            counts.pepper <= recipe.pepper &&
            counts.mushroom <= recipe.mushroom) {
            return MakeResult(DishId::None, RecipeResult::MissingIngredient);
        }
    }
    return MakeResult(DishId::None, RecipeResult::NoMatchingDish);
}

DishId MatchRecipe(const Item& ingredients) {
    return CheckRecipe(ingredients).dish;
}

}  // namespace nmk
