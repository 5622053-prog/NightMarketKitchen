// Classes/Plates/RecipeSelfCheck.cpp
// 两关菜谱自检：精准匹配、加工限制、原料顺序和分值。
//
// 依据：最终要求/夜市游戏_第四阶段三天工作方针.pdf 第 2 页
//   C：新建 RecipeBook，五菜精确匹配，缺料/错料/焦料拒绝，加入顺序不敏感。

#include "RecipeSelfCheck.h"

#include <cstdio>
#include <initializer_list>

#include "RecipeBook.h"
#include "ScoreRules.h"

namespace nmk {
namespace {

int g_checks = 0;
int g_failures = 0;

void check(bool condition, const char* what) {
    ++g_checks;
    if (condition) {
        std::printf("[PASS] %s\n", what);
    } else {
        std::printf("[FAIL] %s\n", what);
        ++g_failures;
    }
}

// 构造一件已熟、未焦的原料
FoodPiece Cooked(IngredientId id, CutState cut = CutState::Whole) {
    FoodPiece piece;
    piece.id = id;
    piece.cut = cut;
    piece.cook = CookState::Cooked;
    piece.heatSeconds = 1.0f;
    return piece;
}

// 构造一锅/一盘“已加工好”的原料组合，顺序即参数顺序
Item Mix(std::initializer_list<FoodPiece> pieces) {
    Item item;
    item.kind = Item::Kind::Piece;
    item.count = 0;
    for (const FoodPiece& piece : pieces) {
        if (item.count < 3) {
            item.parts[item.count] = piece;
            ++item.count;
        }
    }
    return item;
}

}  // namespace

bool RunRecipeSelfCheck() {
    g_checks = 0;
    g_failures = 0;

    // ---- 1. 空输入 / 形态不对 ----
    Item empty;
    check(CheckRecipe(empty).result == RecipeResult::Empty &&
              MatchRecipe(empty) == DishId::None,
          "case1 an empty item is refused");
    check(CheckRecipe(Mix({})).result == RecipeResult::Empty,
          "case1 an empty piece list is refused");

    Item skewer;
    skewer.kind = Item::Kind::Skewer;
    skewer.count = 2;
    skewer.parts[0] = Cooked(IngredientId::Rice);
    skewer.parts[1] = Cooked(IngredientId::Egg);
    check(CheckRecipe(skewer).result == RecipeResult::WrongForm,
          "case1 a skewer is not a stage-4 ingredient list");

    Item tooMany;
    tooMany.kind = Item::Kind::Piece;
    tooMany.count = 4;
    tooMany.parts[0] = Cooked(IngredientId::Rice);
    tooMany.parts[1] = Cooked(IngredientId::Rice);
    tooMany.parts[2] = Cooked(IngredientId::Rice);
    check(CheckRecipe(tooMany).result == RecipeResult::TooManyIngredients,
          "case1 more than three ingredients is refused");

    // ---- 2. 五道菜逐一匹配 ----
    check(CheckRecipe(Mix({Cooked(IngredientId::Egg)})).dish == DishId::FriedEgg,
          "case2 egg matches FriedEgg");
    check(CheckRecipe(Mix({Cooked(IngredientId::Rice)})).dish == DishId::FriedRice,
          "case2 rice matches FriedRice");
    check(CheckRecipe(Mix({Cooked(IngredientId::Rice), Cooked(IngredientId::Egg)})).dish ==
              DishId::EggFriedRice,
          "case2 rice + egg matches EggFriedRice");
    check(CheckRecipe(Mix({Cooked(IngredientId::Rice),
                           Cooked(IngredientId::Beef, CutState::Cuted)}))
                  .dish == DishId::BeefFriedRice,
          "case2 rice + cut beef matches BeefFriedRice");
    check(CheckRecipe(Mix({Cooked(IngredientId::Rice), Cooked(IngredientId::Egg),
                           Cooked(IngredientId::Beef, CutState::Cuted)}))
                  .dish == DishId::BeefEggFriedRice,
          "case2 rice + egg + cut beef matches BeefEggFriedRice");

    // ---- 2b. B 的 Dish 形态：parts 里保留真实原料 ----
    Item dishEgg;
    dishEgg.kind = Item::Kind::Dish;
    dishEgg.count = 1;
    dishEgg.dish = DishId::FriedEgg;
    dishEgg.parts[0] = Cooked(IngredientId::Egg);
    check(CheckRecipe(dishEgg).dish == DishId::FriedEgg,
          "case2b a Dish with one ingredient still matches FriedEgg");

    Item dishTwo;
    dishTwo.kind = Item::Kind::Dish;
    dishTwo.count = 2;
    dishTwo.dish = DishId::EggFriedRice;
    dishTwo.parts[0] = Cooked(IngredientId::Rice);
    dishTwo.parts[1] = Cooked(IngredientId::Egg);
    check(CheckRecipe(dishTwo).dish == DishId::EggFriedRice,
          "case2b a Dish with rice + egg matches EggFriedRice");

    Item dishThree;
    dishThree.kind = Item::Kind::Dish;
    dishThree.count = 3;
    dishThree.dish = DishId::BeefEggFriedRice;
    dishThree.parts[0] = Cooked(IngredientId::Rice);
    dishThree.parts[1] = Cooked(IngredientId::Egg);
    dishThree.parts[2] = Cooked(IngredientId::Beef, CutState::Cuted);
    check(CheckRecipe(dishThree).dish == DishId::BeefEggFriedRice,
          "case2b a Dish with three ingredients matches BeefEggFriedRice");

    Item wrongLabel = dishTwo;
    wrongLabel.dish = DishId::BeefEggFriedRice;
    check(CheckRecipe(wrongLabel).result == RecipeResult::DishMismatch,
          "case2b a Dish whose label disagrees with its parts is refused");

    // Piece 形态也允许 1~3 件，方便 B 在锅/装盘台直接传原料组合
    check(CheckRecipe(Mix({Cooked(IngredientId::Rice), Cooked(IngredientId::Egg)})).dish ==
              DishId::EggFriedRice,
          "case2b a Piece with two cooked ingredients is accepted");

    // ---- 3. 加入顺序不影响结果 ----
    check(CheckRecipe(Mix({Cooked(IngredientId::Beef, CutState::Cuted),
                           Cooked(IngredientId::Rice),
                           Cooked(IngredientId::Egg)}))
                  .dish == DishId::BeefEggFriedRice,
          "case3 the same ingredients in another order match the same dish");
    check(CheckRecipe(Mix({Cooked(IngredientId::Egg),
                           Cooked(IngredientId::Rice)}))
                  .dish == DishId::EggFriedRice,
          "case3 egg before rice still matches EggFriedRice");

    // ---- 4. 缺料 / 多料 ----
    check(CheckRecipe(Mix({Cooked(IngredientId::Egg),
                           Cooked(IngredientId::Beef, CutState::Cuted)}))
                  .result == RecipeResult::MissingIngredient,
          "case4 egg + beef without rice is refused as missing rice");
    check(CheckRecipe(Mix({Cooked(IngredientId::Rice),
                           Cooked(IngredientId::Rice)}))
                  .result == RecipeResult::ExtraIngredient,
          "case4 two portions of rice are refused as extra");

    // ---- 5. 生 / 焦 / 牛肉未切 ----
    FoodPiece rawEgg;
    rawEgg.id = IngredientId::Egg;
    rawEgg.cook = CookState::Raw;
    check(CheckRecipe(Mix({Cooked(IngredientId::Rice), rawEgg})).result ==
              RecipeResult::RawIngredient,
          "case5 a raw ingredient is refused");

    FoodPiece burntEgg;
    burntEgg.id = IngredientId::Egg;
    burntEgg.cook = CookState::Burnt;
    check(CheckRecipe(Mix({Cooked(IngredientId::Rice), burntEgg})).result ==
              RecipeResult::BurntIngredient,
          "case5 a burnt ingredient is refused");

    check(CheckRecipe(Mix({Cooked(IngredientId::Rice),
                           Cooked(IngredientId::Beef, CutState::Whole)}))
                  .result == RecipeResult::BeefNotCut,
          "case5 whole beef without cutting is refused");

    // ---- 6. 炭烤菜和跨关原料误配 ----
    const auto pepper = Cooked(IngredientId::Pepper);
    const auto mushroom = Cooked(IngredientId::Mushroom, CutState::Cuted);
    const auto beef = Cooked(IngredientId::Beef, CutState::Cuted);
    check(MatchRecipe(Mix({pepper})) == DishId::GrilledPepper, "whole grilled pepper");
    check(MatchRecipe(Mix({mushroom})) == DishId::GrilledMushroom, "chopped grilled mushroom");
    check(MatchRecipe(Mix({beef, pepper})) == DishId::PepperBeefSkewer, "pepper and beef platter");
    check(MatchRecipe(Mix({mushroom, beef})) == DishId::MushroomBeefSkewer, "mushroom and beef platter");
    check(CheckRecipe(Mix({Cooked(IngredientId::Mushroom)})).result == RecipeResult::MushroomNotCut,
          "whole mushroom refused");
    check(CheckRecipe(Mix({Cooked(IngredientId::Rice), pepper})).result == RecipeResult::NoMatchingDish,
          "cross-level ingredients don't match a dish");
    check(CheckRecipe(Mix({Cooked(static_cast<IngredientId>(999))})).result == RecipeResult::UnknownIngredient,
          "unknown ingredient refused");

    // === [本步新增：第二关配方补测] begin ===
    // 选自 C 的 PR #16。菜单隔离继续用场景回归验证。
    const auto wholeBeef = Cooked(IngredientId::Beef);
    check(MatchRecipe(Mix({beef, mushroom})) == DishId::MushroomBeefSkewer,
          "platter ingredients are order-insensitive");
    check(CheckRecipe(Mix({pepper, wholeBeef})).result == RecipeResult::BeefNotCut,
          "whole beef in pepper platter is refused");
    check(CheckRecipe(Mix({mushroom, wholeBeef})).result == RecipeResult::BeefNotCut,
          "whole beef in mushroom platter is refused");
    check(CheckRecipe(Mix({mushroom, mushroom})).result == RecipeResult::ExtraIngredient,
          "two mushrooms are refused as extra");
    check(CheckRecipe(Mix({pepper, mushroom})).result == RecipeResult::NoMatchingDish,
          "pepper plus mushroom alone has no recipe");

    Item dishPlatter = Mix({pepper, beef});
    dishPlatter.kind = Item::Kind::Dish;
    dishPlatter.dish = DishId::PepperBeefSkewer;
    const RecipeMatch platter = CheckRecipe(dishPlatter);
    check(platter.result == RecipeResult::Ok && platter.dish == DishId::PepperBeefSkewer,
          "labelled pepper beef dish matches its parts");

    check(ScoreForDish(DishId::GrilledPepper) == kGrilledPepperScore,
          "grilled pepper uses the configured score");
    check(ScoreForDish(DishId::GrilledMushroom) == kGrilledMushroomScore,
          "grilled mushroom uses the configured score");
    check(ScoreForDish(DishId::PepperBeefSkewer) == kPepperBeefScore,
          "pepper beef platter uses the configured score");
    check(ScoreForDish(DishId::MushroomBeefSkewer) == kMushroomBeefScore,
          "mushroom beef platter uses the configured score");
    // === [本步新增：第二关配方补测] end ===

    // ---- 7. 米饭的切配状态不影响结果 ----
    check(CheckRecipe(Mix({Cooked(IngredientId::Rice, CutState::Cuted)})).dish ==
              DishId::FriedRice,
          "case7 rice still matches even if its cut flag is set");

    // ---- 8. MatchRecipe 与 CheckRecipe 保持一致 ----
    const Item beefEggRice = Mix({Cooked(IngredientId::Rice), Cooked(IngredientId::Egg),
                                  Cooked(IngredientId::Beef, CutState::Cuted)});
    const RecipeMatch match = CheckRecipe(beefEggRice);
    check(match.result == RecipeResult::Ok && match.dish == DishId::BeefEggFriedRice,
          "case8 CheckRecipe reports Ok and the dish");
    check(MatchRecipe(beefEggRice) == match.dish,
          "case8 MatchRecipe returns the same dish");

    std::printf("[summary] %d checks, %d failed\n", g_checks, g_failures);
    if (g_failures == 0) {
        std::printf("SELFCHECK PASS\n");
        return true;
    }
    std::printf("SELFCHECK FAIL: %d case(s) failed\n", g_failures);
    return false;
}

}  // namespace nmk
