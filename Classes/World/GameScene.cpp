#include "World/GameScene.h"
#include "World/KitchenText.h"

#include "Gameplay/Stage4SelfCheck.h"
#include "Plates/RecipeSelfCheck.h"
#include "Plates/RecipeBook.h"
#include "Plates/ScoreRules.h"
#include "Gameplay/FoodRules.h"
#include "Gameplay/FoodSelfCheck.h"
#include "Gameplay/FoodTypes.h"
#include "Gameplay/FriedEggSelfCheck.h"
#include "Gameplay/PickupSelfCheck.h"
#include "Plates/PlateSelfCheck.h"
#include "Plates/OrderSelfCheck.h" // 引入 C 的订单自检，开局一并验证订单与洗盘规则

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace
{
constexpr unsigned short kWorldMask = static_cast<unsigned short>(cocos2d::CameraFlag::USER1);
constexpr float kPlayerSpeed = 2.8f;

// 统一从 stall/*.c3t 创建轻量 3D 模型并设置位置、缩放、颜色与 3D 摄像机掩码
cocos2d::Sprite3D* CreateShape(cocos2d::Node* parent,
                                bool round,
                                const cocos2d::Vec3& position,
                                const cocos2d::Vec3& scale,
                                const cocos2d::Color3B& tint)
{
    auto* sprite = cocos2d::Sprite3D::create(round ? "stall/round.c3t" : "stall/block.c3t");
    if (sprite == nullptr)
    {
        return nullptr;
    }
    sprite->setPosition3D(position);
    sprite->setScaleX(scale.x);
    sprite->setScaleY(scale.y);
    sprite->setScaleZ(scale.z);
    sprite->setColor(tint);
    if (parent != nullptr)
    {
        parent->addChild(sprite);
    }
    sprite->setCameraMask(kWorldMask);
    return sprite;
}

// 阶段7：加载 OBJ 低面数模型。OBJ/MTL 由 Blender 或
// scripts/generate_stage7_sample_models.py 生成，材质颜色由 MTL 提供。
cocos2d::Sprite3D* CreateModel(cocos2d::Node* parent,
                                const std::string& path,
                                const cocos2d::Vec3& position,
                                const cocos2d::Vec3& scale)
{
    auto* sprite = cocos2d::Sprite3D::create(path);
    if (sprite == nullptr)
    {
        return nullptr;
    }
    sprite->setPosition3D(position);
    sprite->setScaleX(scale.x);
    sprite->setScaleY(scale.y);
    sprite->setScaleZ(scale.z);
    if (parent != nullptr)
    {
        parent->addChild(sprite);
    }
    sprite->setCameraMask(kWorldMask);
    return sprite;
}

using nmk::DishName;
using nmk::PieceName;
// === [本步新增：第六阶段操作提示] begin ===

bool HasBurntIngredient(const nmk::Item& food)
{
    return std::any_of(food.parts, food.parts + food.count,
        [](const nmk::FoodPiece& part) { return part.cook == nmk::CookState::Burnt; });
}

// 只有能实际装盘的东西显示操作提示。装盘本身仍由统一交互处理。
bool IsPlateable(const nmk::Item& food)
{
    return HasBurntIngredient(food) || nmk::CheckRecipe(food).result == nmk::RecipeResult::Ok;
}
// === [本步新增：第六阶段操作提示] end ===
std::string DescribeFoodItem(const nmk::Item& item)
{
    if (item.kind == nmk::Item::Kind::Dish) return DishName(item.dish);
    std::string text;
    for (int i = 0; i < item.count; ++i)
    {
        const auto& part = item.parts[i];
        if (i) text += "+";
        text += PieceName(part);
        if (part.cook == nmk::CookState::Burnt) text += "(焦)";
        else if (part.cook == nmk::CookState::Cooked) text += "(熟)";
        else if (part.heatSeconds > 0) text += "(半熟)";
    }
    return text;
}

// 看整锅。只要有一份焦了就变黑，全部成熟才变金色。
cocos2d::Color3B ColorForFoodItem(const nmk::Item& item)
{
    bool ready = true;
    for (int i = 0; i < item.count; ++i)
    {
        if (item.parts[i].cook == nmk::CookState::Burnt) return {48, 40, 38};
        if (item.parts[i].cook != nmk::CookState::Cooked) ready = false;
    }
    if (ready) return {255, 192, 54};
    if (item.count > 1) return {230, 163, 115};
    if (item.parts[0].id == nmk::IngredientId::Beef) return {176, 68, 54};
    if (item.parts[0].id == nmk::IngredientId::Egg) return {252, 191, 133};
    if (item.parts[0].id == nmk::IngredientId::Pepper) return {96, 166, 62};
    if (item.parts[0].id == nmk::IngredientId::Mushroom) return {154, 104, 74};
    return {255, 244, 214};
}
// 按 C 的 PlateSystem 状态返回盘子描述
std::string DescribePlate(nmk::PlateId id, const nmk::PlateSystem& plates)
{
    if (!plates.isValidId(id))
    {
        return "无效餐盘";
    }
    const nmk::PlateState state = plates.state(id);
    const std::string suffix = "#" + std::to_string(id);
    switch (state)
    {
    case nmk::PlateState::Free:
        return "净盘 " + suffix;
    case nmk::PlateState::Loaded:
    {
        const auto tag = plates.item(id, 0);
        return std::string(nmk::TagCook(tag) == nmk::CookState::Burnt
            ? "焦食" : DishName(nmk::TagDish(tag))) + " " + suffix;
    }
    case nmk::PlateState::AwaitingReturn:
        return "待回收 " + suffix;
    case nmk::PlateState::Dirty:
        return "脏盘 " + suffix;
    case nmk::PlateState::Washing:
        return "洗盘中 " + suffix;
    }
    return "餐盘 " + suffix;
}

// 按盘子状态决定 3D 盘体颜色（净盘洁白 / 脏盘或洗中灰褐）
cocos2d::Color3B ColorForPlate(nmk::PlateId id, const nmk::PlateSystem& plates)
{
    const nmk::PlateState state = plates.state(id);
    if (state == nmk::PlateState::Dirty || state == nmk::PlateState::Washing)
    {
        return cocos2d::Color3B(156, 134, 98);
    }
    return cocos2d::Color3B(240, 238, 216);
}

// 共用盘面模型。用金黄、米白、棕色区分配料，准确菜名显示在手持提示中。
bool ShowDish(nmk::PlateId id, const nmk::PlateSystem& plates,
              cocos2d::Sprite3D* base, cocos2d::Sprite3D* topping)
{
    if (!plates.isValidId(id) || plates.state(id) != nmk::PlateState::Loaded)
        return false;
    const auto tag = plates.item(id, 0);
    if (nmk::TagCook(tag) == nmk::CookState::Burnt)
    {
        if (base) base->setColor({59, 46, 42});
        if (topping) topping->setColor({40, 30, 28});
        return true;
    }
    const auto dish = nmk::TagDish(tag);
    const bool pepper = dish == nmk::DishId::GrilledPepper || dish == nmk::DishId::PepperBeefSkewer;
    const bool mushroom = dish == nmk::DishId::GrilledMushroom || dish == nmk::DishId::MushroomBeefSkewer;
    if (pepper || mushroom)
    {
        if (base) base->setColor(pepper ? cocos2d::Color3B(112, 153, 59) : cocos2d::Color3B(157, 105, 64));
        if (topping) topping->setColor(dish == nmk::DishId::GrilledPepper || dish == nmk::DishId::GrilledMushroom
                         ? cocos2d::Color3B(211, 154, 73) : cocos2d::Color3B(127, 61, 44));
        return true;
    }
    const bool beef = dish == nmk::DishId::BeefFriedRice || dish == nmk::DishId::BeefEggFriedRice;
    if (base)
        base->setColor(dish == nmk::DishId::FriedEgg ? cocos2d::Color3B::WHITE :
                       dish == nmk::DishId::BeefEggFriedRice ? cocos2d::Color3B(255, 190, 60) :
                       cocos2d::Color3B(245, 219, 158));
    if (topping)
        topping->setColor(beef ? cocos2d::Color3B(144, 60, 35) :
                          dish == nmk::DishId::FriedRice ? cocos2d::Color3B(255, 242, 188) :
                          cocos2d::Color3B(255, 165, 10));
    return true;
}
} // namespace

bool GameScene::init()
{
    if (!cocos2d::Scene::init())
    {
        return false;
    }

    // 1. 开局运行规则自检；自检使用局部测试对象，不影响本局玩家的盘子和订单
    const bool foodOk = nmk::RunFoodSelfCheck();
    const bool platesOk = nmk::RunPlateSelfCheck();
    const bool pickupOk = nmk::RunPickupSelfCheck();
    const bool cookingOk = nmk::RunFriedEggSelfCheck();
    const bool ordersOk = nmk::RunOrderSelfCheck(); // 调用 C 的订单模块自检；返回 true 表示全部检查通过
    // 在临时对象上验证五菜、配方与订单，避免自检改变真实游戏。
    const bool stoveOk = nmk::RunStage4SelfCheck();
    const bool recipeOk = nmk::RunRecipeSelfCheck();
    const bool timedOk = nmk::RunStage4OrderSelfCheck();
    const bool ok = foodOk && platesOk && pickupOk && cookingOk && ordersOk &&
                    stoveOk && recipeOk && timedOk;
    selfCheckSummary_ = ok ? "" : "Self-check failed";
    CCLOG("Stage 4 checks: %s", ok ? "PASS" : "FAIL");

    // 2. 初始化地图数据与 3D / 2D 视图层
    stations_ = nmk::BuildStations(level_);
    const auto visibleSize = cocos2d::Director::getInstance()->getVisibleSize();
    if (!buildWorldVisuals(visibleSize) || !buildHudVisuals(visibleSize))
    {
        return false;
    }

    // 3. 注册键盘监听（WASD 移动，E 单次防连发，F 切配或洗盘，P 暂停或继续，R 重开）
    auto* keyboard = cocos2d::EventListenerKeyboard::create();
    if (keyboard == nullptr)
    {
        return false;
    }

    keyboard->onKeyPressed = [this](cocos2d::EventKeyboard::KeyCode key, cocos2d::Event*)
    {
        using Key = cocos2d::EventKeyboard::KeyCode;
        if (inLevelMenu_)
        {
            if (key == Key::KEY_1) startLevel(nmk::LevelId::Rice);
            else if (key == Key::KEY_2) startLevel(nmk::LevelId::Grill);
            return;
        }
        if (key == Key::KEY_M && !round_.playing())
        {
            inLevelMenu_ = true;
            stopInput();
            refreshProgressBars();
            return;
        }
        if (key == Key::KEY_R && !resetKeyDown_)
        {
            resetKeyDown_ = true;
            resetScene();
            return;
        }
        if (key == Key::KEY_P && !pauseKeyDown_)
        {
            pauseKeyDown_ = true;
            round_.togglePause();
            stopInput(); // 避免暂停前按住的方向和加工键继续生效
            refreshProgressBars();
            return;
        }
        if (!round_.playing()) return;
        setMoveKey(key, true);
        if (key == Key::KEY_E && !interactKeyDown_)
        {
            interactKeyDown_ = true;
            interactPending_ = true; // 本帧只受理一次，不在按键回调里直接结算
        }
        if (key == Key::KEY_F) workKeyDown_ = true;
    };

    keyboard->onKeyReleased = [this](cocos2d::EventKeyboard::KeyCode key, cocos2d::Event*)
    {
        setMoveKey(key, false);
        if (key == cocos2d::EventKeyboard::KeyCode::KEY_P) pauseKeyDown_ = false;
        if (key == cocos2d::EventKeyboard::KeyCode::KEY_E)
        {
            interactKeyDown_ = false;
        }
        else if (key == cocos2d::EventKeyboard::KeyCode::KEY_F)
        {
            workKeyDown_ = false;
        }
        else if (key == cocos2d::EventKeyboard::KeyCode::KEY_R)
        {
            resetKeyDown_ = false;
        }
    };

    getEventDispatcher()->addEventListenerWithSceneGraphPriority(keyboard, this);

    // 4. 初始化一局数据并启动每帧更新
    resetScene();
    scheduleUpdate();
    return true;
}

bool GameScene::buildWorldVisuals(const cocos2d::Size& visibleSize)
{
    cocos2d::Director::getInstance()->setClearColor({0.095f, 0.15f, 0.19f, 1.0f});

    // A1: 固定斜俯视 3D 透视摄像机，保证全厨房完整同框且顶部留出深色空域给 HUD 不遮挡雨棚/招牌
    auto* cam = cocos2d::Camera::createPerspective(
        35.0f, visibleSize.width / visibleSize.height, 0.1f, 80.0f);
    if (cam == nullptr)
    {
        return false;
    }
    cam->setPosition3D({4.0f, 11.4f, 12.1f});
    cam->lookAt({4.0f, 0.0f, 1.95f});
    cam->setCameraFlag(cocos2d::CameraFlag::USER1);
    cam->setDepth(-1);
    addChild(cam);

    auto* dirLight = cocos2d::DirectionLight::create(
        {-0.35f, -1.0f, -0.5f}, cocos2d::Color3B(195, 180, 165));
    auto* ambLight = cocos2d::AmbientLight::create(cocos2d::Color3B(148, 152, 164));
    if (dirLight == nullptr || ambLight == nullptr)
    {
        return false;
    }
    addChild(dirLight);
    addChild(ambLight);

    world_ = cocos2d::Node::create();
    if (world_ == nullptr)
    {
        return false;
    }
    addChild(world_);

    if (!buildKitchenVisuals()) return false;

    // A1: 阶段7 厨师改为 OBJ 低面数模型；朝向由模型正面 +Z 保证
    chef_ = cocos2d::Node::create();
    if (chef_ == nullptr)
    {
        return false;
    }
    world_->addChild(chef_);
    if (CreateModel(chef_, "stall/chef.obj", {0.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f}) == nullptr)
    {
        return false;
    }

    // 厨师右前方的手持 3D 挂件（食物、盘子与盘上成品）
    handFoodNode_ = CreateShape(chef_, true, {0.28f, 0.44f, 0.30f}, {0.25f, 0.22f, 0.25f},
                                cocos2d::Color3B(255, 244, 214));
    handPlateNode_ = CreateModel(chef_, "stall/plate_clean.obj", {0.28f, 0.43f, 0.32f}, {1.0f, 1.0f, 1.0f});
    handEggWhiteNode_ = CreateShape(chef_, true, {0.28f, 0.47f, 0.32f}, {0.28f, 0.05f, 0.26f},
                                    cocos2d::Color3B(250, 248, 238));
    handEggYolkNode_ = CreateShape(chef_, true, {0.28f, 0.50f, 0.32f}, {0.14f, 0.06f, 0.14f},
                                   cocos2d::Color3B(255, 195, 45));

    // 阶段7 小样：青椒的整/切/熟/焦四种挂件，后续替换全部五类原料
    handPepperWholeNode_ = CreateModel(chef_, "stall/pepper_whole.obj", {0.28f, 0.40f, 0.30f}, {0.72f, 0.72f, 0.72f});
    handPepperCutNode_ = CreateModel(chef_, "stall/pepper_cut.obj", {0.28f, 0.40f, 0.30f}, {0.72f, 0.72f, 0.72f});
    handPepperCookedNode_ = CreateModel(chef_, "stall/pepper_cooked.obj", {0.28f, 0.40f, 0.30f}, {0.72f, 0.72f, 0.72f});
    handPepperBurntNode_ = CreateModel(chef_, "stall/pepper_burnt.obj", {0.28f, 0.40f, 0.30f}, {0.72f, 0.72f, 0.72f});
    if (handPlateNode_ == nullptr || handPepperWholeNode_ == nullptr ||
        handPepperCutNode_ == nullptr || handPepperCookedNode_ == nullptr ||
        handPepperBurntNode_ == nullptr)
    {
        return false;
    }

    // 当前选中工位的黄色高亮指示球与台面框板
    markerBall_ = CreateShape(world_, true, {0.0f, 1.25f, 0.0f}, {0.22f, 0.22f, 0.22f},
                              cocos2d::Color3B(255, 212, 48));
    markerRing_ = CreateShape(world_, false, {0.0f, 0.65f, 0.0f}, {0.98f, 0.03f, 0.98f},
                              cocos2d::Color3B(255, 224, 90));
    if (markerBall_ == nullptr || markerRing_ == nullptr)
    {
        return false;
    }

    world_->setCameraMask(kWorldMask);
    return true;
}

bool GameScene::buildKitchenVisuals()
{
    const bool grill = level_ == nmk::LevelId::Grill;
    auto* next = cocos2d::Node::create();
    if (!next || !CreateShape(next, false, {4.0f, -0.44f, 2.5f}, {9.4f, 0.48f, 6.4f},
                              cocos2d::Color3B(87, 62, 59)))
        return false;
    if (kitchen_) kitchen_->removeFromParent();
    kitchen_ = next;
    world_->addChild(kitchen_);
    // 后排条纹雨棚与暖灯笼（沿用原型视觉，位置不遮挡后排锅与出餐口）
    for (int i = 0; i < 8; ++i)
    {
        CreateShape(kitchen_, false, {i * 0.43f + 0.52f, 1.82f, -0.50f}, {0.44f, 0.12f, 0.65f},
                    (i % 2 != 0) ? cocos2d::Color3B(238, 201, 155)
                                 : grill ? cocos2d::Color3B(59, 106, 105) : cocos2d::Color3B(181, 68, 48));
    }
    for (float x : {0.31f, 3.74f, 7.80f})
    {
        CreateShape(kitchen_, false, {x, 0.90f, -0.52f}, {0.10f, 1.80f, 0.10f},
                    cocos2d::Color3B(99, 67, 51));
        CreateShape(kitchen_, true, {x, 1.50f, -0.22f}, {0.29f, 0.39f, 0.29f},
                    cocos2d::Color3B(245, 119, 47));
    }

    // 9×6 棋盘格地板
    for (int row = 0; row < nmk::kLevel1Rows; ++row)
    {
        for (int col = 0; col < nmk::kLevel1Cols; ++col)
        {
            CreateShape(kitchen_, false, {static_cast<float>(col), -0.12f, static_cast<float>(row)},
                        {0.99f, 0.24f, 0.99f},
                        ((row + col) % 2 == 0) ? (grill ? cocos2d::Color3B(153, 149, 136) : cocos2d::Color3B(211, 183, 143))
                                               : (grill ? cocos2d::Color3B(178, 172, 151) : cocos2d::Color3B(231, 201, 161)));
        }
    }

    // 两张图都有六张空桌、两个加热位和相同的餐盘循环。
    rackPlateNodes_.clear();
    returnPlateNodes_.clear();
    for (const auto& cell : stations_)
    {
        buildStationDecor(cell);
    }


    kitchen_->setCameraMask(kWorldMask);
    return true;
}

void GameScene::startLevel(nmk::LevelId level)
{
    if (level != level_)
    {
        const auto previous = level_;
        level_ = level;
        stations_ = nmk::BuildStations(level_);
        if (!buildKitchenVisuals())
        {
            level_ = previous;
            stations_ = nmk::BuildStations(previous);
            resultText_->setString("地图加载失败，请重试。");
            return;
        }
    }
    // 切关和同关重开共用清零路径，盘子、食材、时钟与订单不会残留。
    inLevelMenu_ = false;
    resetScene();
}

void GameScene::buildStationDecor(const nmk::StationCell& cell)
{
    const float x = static_cast<float>(cell.col);
    const float z = static_cast<float>(cell.row);

    // 洗盘区用蓝绿色柜体，垃圾桶用深灰柜体，其余用暖红棕柜体
    cocos2d::Color3B baseColor(163, 82, 60);
    if (cell.kind == nmk::StationKind::DirtyReturn ||
        cell.kind == nmk::StationKind::WashSink ||
        cell.kind == nmk::StationKind::PlateRack)
    {
        baseColor = cocos2d::Color3B(70, 122, 127);
    }
    else if (cell.kind == nmk::StationKind::TrashBin)
    {
        baseColor = cocos2d::Color3B(76, 80, 86);
    }

    CreateShape(kitchen_, false, {x, 0.28f, z}, {0.94f, 0.56f, 0.94f}, baseColor);
    CreateShape(kitchen_, false, {x, 0.60f, z}, {0.94f, 0.09f, 0.94f},
                cocos2d::Color3B(231, 202, 155));

    switch (cell.kind)
    {
    case nmk::StationKind::EmptyTable:
    {
        TableVisualNodes nodes;
        nodes.food = CreateShape(kitchen_, true, {x, 0.77f, z}, {0.30f, 0.24f, 0.28f},
                                 cocos2d::Color3B(255, 244, 214));
        nodes.plate = CreateShape(kitchen_, true, {x, 0.69f, z}, {0.58f, 0.08f, 0.54f},
                                  cocos2d::Color3B(240, 238, 216));
        nodes.eggWhite = CreateShape(kitchen_, true, {x, 0.74f, z}, {0.38f, 0.05f, 0.34f},
                                     cocos2d::Color3B(250, 248, 238));
        nodes.eggYolk = CreateShape(kitchen_, true, {x, 0.78f, z}, {0.18f, 0.06f, 0.18f},
                                    cocos2d::Color3B(255, 195, 45));
        if (cell.subIndex >= 0 && cell.subIndex < static_cast<int>(tableVisuals_.size()))
        {
            tableVisuals_[cell.subIndex] = nodes;
        }
        break;
    }
    case nmk::StationKind::PepperBin:
    case nmk::StationKind::MushroomBin:
    case nmk::StationKind::RiceBin:
    case nmk::StationKind::EggCrate:
    case nmk::StationKind::BeefBox:
    {
        const cocos2d::Color3B itemColor =
            (cell.kind == nmk::StationKind::PepperBin) ? cocos2d::Color3B(98, 169, 60)
            : (cell.kind == nmk::StationKind::MushroomBin) ? cocos2d::Color3B(143, 98, 69)
            : (cell.kind == nmk::StationKind::BeefBox) ? cocos2d::Color3B(161, 63, 57)
            : (cell.kind == nmk::StationKind::EggCrate) ? cocos2d::Color3B(239, 178, 106)
                                                        : cocos2d::Color3B(255, 244, 214);
        for (int j = 0; j < 3; ++j)
        {
            CreateShape(kitchen_, true,
                        {x + (j - 1) * 0.20f, 0.75f, z + (j % 2) * 0.10f},
                        {0.25f, 0.22f, 0.23f}, itemColor);
        }
        break;
    }
    case nmk::StationKind::CuttingBoard:
        boardFood_ = CreateShape(kitchen_, false, {x, 0.81f, z}, {0.42f, 0.16f, 0.32f},
                                 cocos2d::Color3B(185, 64, 48));
        CreateShape(kitchen_, false, {x, 0.69f, z}, {0.67f, 0.08f, 0.50f},
                    cocos2d::Color3B(174, 115, 60));
        break;
    case nmk::StationKind::Grill:
    case nmk::StationKind::Wok:
    {
        if (cell.kind == nmk::StationKind::Grill)
        {
            CreateShape(kitchen_, false, {x, 0.70f, z}, {0.76f, 0.15f, 0.65f},
                        cocos2d::Color3B(54, 49, 47));
            CreateShape(kitchen_, false, {x, 0.76f, z}, {0.64f, 0.04f, 0.52f},
                        cocos2d::Color3B(216, 91, 43));
            for (int j = -2; j <= 2; ++j)
                CreateShape(kitchen_, false, {x + j * 0.13f, 0.80f, z}, {0.04f, 0.05f, 0.62f},
                            cocos2d::Color3B(53, 52, 51));
        }
        else
        {
            CreateShape(kitchen_, true, {x, 0.69f, z}, {0.72f, 0.18f, 0.68f},
                        cocos2d::Color3B(48, 57, 62));
            CreateShape(kitchen_, false, {x + 0.34f, 0.72f, z + 0.18f}, {0.34f, 0.07f, 0.09f},
                        cocos2d::Color3B(74, 52, 45));
        }
        if (cell.subIndex >= 0 && cell.subIndex < static_cast<int>(wokFoodNodes_.size()))
        {
            wokFoodNodes_[cell.subIndex] = CreateShape(
                world_, true, {x, 0.78f, z}, {0.38f, 0.14f, 0.34f},
                cocos2d::Color3B(255, 244, 214));
        }
        break;
    }
    case nmk::StationKind::ServingCounter:
        CreateShape(kitchen_, false, {x, 1.22f, z - 0.24f}, {0.09f, 1.20f, 0.09f},
                    cocos2d::Color3B(95, 64, 43));
        CreateShape(kitchen_, false, {x, 1.65f, z - 0.21f}, {0.85f, 0.44f, 0.11f},
                    cocos2d::Color3B(225, 85, 49));
        CreateShape(kitchen_, false, {x, 0.67f, z}, {0.66f, 0.06f, 0.56f},
                    cocos2d::Color3B(236, 128, 72));
        break;
    case nmk::StationKind::PlatingStation:
        CreateShape(kitchen_, false, {x, 0.66f, z}, {0.72f, 0.04f, 0.62f},
                    cocos2d::Color3B(218, 224, 200));
        platingPlateNode_ = CreateShape(kitchen_, true, {x, 0.71f, z}, {0.58f, 0.08f, 0.54f},
                                        cocos2d::Color3B(240, 238, 216));
        platingEggWhiteNode_ = CreateShape(kitchen_, true, {x, 0.76f, z}, {0.38f, 0.05f, 0.34f},
                                           cocos2d::Color3B(250, 248, 238));
        platingEggYolkNode_ = CreateShape(kitchen_, true, {x, 0.80f, z}, {0.18f, 0.06f, 0.18f},
                                          cocos2d::Color3B(255, 195, 45));
        break;
    case nmk::StationKind::TrashBin:
        CreateShape(kitchen_, true, {x, 0.70f, z}, {0.62f, 0.14f, 0.62f},
                    cocos2d::Color3B(44, 47, 52));
        CreateShape(kitchen_, false, {x, 0.65f, z}, {0.58f, 0.04f, 0.58f},
                    cocos2d::Color3B(210, 92, 62));
        break;
    case nmk::StationKind::DirtyReturn:
        CreateShape(kitchen_, false, {x, 0.66f, z}, {0.70f, 0.04f, 0.60f},
                    cocos2d::Color3B(162, 134, 96));
        for (std::uint32_t i = 0; i < plateSystem_.plateCount(); ++i)
        {
            returnPlateNodes_.push_back(CreateShape(
                world_, true, {x, 0.71f + static_cast<float>(i) * 0.07f, z},
                {0.56f, 0.07f, 0.52f}, cocos2d::Color3B(156, 134, 98)));
        }
        break;
    case nmk::StationKind::WashSink:
        CreateShape(kitchen_, true, {x, 0.68f, z}, {0.74f, 0.09f, 0.62f},
                    cocos2d::Color3B(94, 174, 186));
        sinkPlateNode_ = CreateShape(kitchen_, true, {x, 0.74f, z}, {0.54f, 0.08f, 0.50f},
                                     cocos2d::Color3B(156, 134, 98));
        break;
    case nmk::StationKind::PlateRack:
        for (std::uint32_t i = 0; i < plateSystem_.plateCount(); ++i)
        {
            rackPlateNodes_.push_back(CreateShape(
                world_, true, {x, 0.69f + static_cast<float>(i) * 0.07f, z},
                {0.56f, 0.07f, 0.52f}, cocos2d::Color3B(240, 238, 216)));
        }
        break;
    }
}

void GameScene::stopInput()
{
    moveLeft_ = moveRight_ = moveUp_ = moveDown_ = false;
    interactPending_ = false;
    workKeyDown_ = false;
}

void GameScene::addNextOrder()
{
    // 顺序固定，方便首次试玩先学简单菜。只排菜号，不重复实现配方。
    using nmk::DishId;
    static const std::array<DishId, 5> menu{
        DishId::FriedEgg, DishId::FriedRice, DishId::EggFriedRice,
        DishId::BeefFriedRice, DishId::BeefEggFriedRice
    };
    static const std::array<DishId, 4> grillMenu{
        DishId::GrilledPepper, DishId::GrilledMushroom,
        DishId::PepperBeefSkewer, DishId::MushroomBeefSkewer
    };
    const bool grill = level_ == nmk::LevelId::Grill;
    const auto dish = grill ? grillMenu[nextDish_] : menu[nextDish_];
    const int count = static_cast<int>(grill ? grillMenu.size() : menu.size());
    if (orderBook_.addOrder(dish)) nextDish_ = (nextDish_ + 1) % count;
}

void GameScene::resetScene()
{
    round_.reset();
    levelLabel_->setString(std::string("夜市厨房    /    ") + nmk::LevelName(level_));
    stopInput();
    const auto spawn = nmk::SpawnFor(level_);
    playerX_ = spawn.x;
    playerZ_ = spawn.z;
    faceX_ = 0.0f;
    faceZ_ = 1.0f;

    handKind_ = HandKind::None;
    heldFood_ = nmk::Item{};
    heldPlateId_ = nmk::kInvalidPlateId;

    emptyTables_.assign(6, nmk::EmptyTable{});
    tablePlateIds_.assign(6, nmk::kInvalidPlateId);
    for (auto& wok : woks_)
    {
        wok.Clear();
    }
    board_.Clear();
    platingStation_.Clear();

    plateSystem_.reset();
    plateLocations_.assign(plateSystem_.plateCount(), PlateLocation::OnRack);
    returnQueue_.clear();

    orderBook_.reset();
    servedCount_ = 0;
    nextDish_ = 0;
    addNextOrder();  // 开局先出两单，第三单错峰进来
    addNextOrder();
    refillIn_ = 6.0f;
    feedbackText_ = level_ == nmk::LevelId::Grill
        ? "青椒直接烤，牛肉和香菇先切。净盘可放在普通桌上。"
        : "从右下角拿净盘，放到空桌或装盘台。熟菜可直接装进净盘。";

    if (chef_ != nullptr)
    {
        chef_->setPosition3D({playerX_, 0.0f, playerZ_});
        chef_->setRotation3D(
            {0.0f, CC_RADIANS_TO_DEGREES(std::atan2(faceX_, faceZ_)), 0.0f});
    }
    selectedStationIndex_ = nmk::FindTargetStation(
        stations_, playerX_, playerZ_, faceX_, faceZ_);

    refreshVisuals();
    refreshProgressBars();
}

void GameScene::setMoveKey(cocos2d::EventKeyboard::KeyCode key, bool isPressed)
{
    if (key == cocos2d::EventKeyboard::KeyCode::KEY_D)
    {
        moveRight_ = isPressed;
    }
    else if (key == cocos2d::EventKeyboard::KeyCode::KEY_A)
    {
        moveLeft_ = isPressed;
    }
    else if (key == cocos2d::EventKeyboard::KeyCode::KEY_W)
    {
        moveUp_ = isPressed;
    }
    else if (key == cocos2d::EventKeyboard::KeyCode::KEY_S)
    {
        moveDown_ = isPressed;
    }
}

void GameScene::update(float dt)
{
    // 暂停、结算后不推进任何模块。与移动一样，切窗时限制单帧最大步长。
    if (inLevelMenu_ || !round_.playing()) return;
    const float stepDt = round_.advance(std::min(dt, 0.05f));
    const auto oldCount = orderBook_.orderCount();
    orderBook_.update(stepDt);
    const bool expired = orderBook_.orderCount() < oldCount;
    if (round_.finished())
    {
        stopInput(); // 最后一帧不能交单或触发按键
        refreshProgressBars();
        return;
    }
    const bool usedStation = interactPending_;
    std::string actionMessage;
    if (interactPending_)
    {
        interactPending_ = false;
        handleInteract(); // 先移除过期单，再处理交单
        actionMessage = feedbackText_;
    }
    if (orderBook_.orderCount() < nmk::kMaxOrders)
    {
        refillIn_ -= stepDt;
        if (refillIn_ <= 0)
        {
            addNextOrder();
            refillIn_ = 6.0f;
        }
    }

    const float dx = (moveRight_ ? 1.0f : 0.0f) - (moveLeft_ ? 1.0f : 0.0f);
    const float dz = (moveDown_ ? 1.0f : 0.0f) - (moveUp_ ? 1.0f : 0.0f);
    const float len = std::sqrt(dx * dx + dz * dz);
    if (len > 0.0f)
    {
        faceX_ = dx / len;
        faceZ_ = dz / len;
        const float step = kPlayerSpeed * stepDt;
        if (nmk::CanStandAt(playerX_ + faceX_ * step, playerZ_, level_))
        {
            playerX_ += faceX_ * step;
        }
        if (nmk::CanStandAt(playerX_, playerZ_ + faceZ_ * step, level_))
        {
            playerZ_ += faceZ_ * step;
        }
        if (chef_ != nullptr)
        {
            chef_->setPosition3D({playerX_, 0.0f, playerZ_});
            chef_->setRotation3D(
                {0.0f, CC_RADIANS_TO_DEGREES(std::atan2(faceX_, faceZ_)), 0.0f});
        }
    }

    // 2. 同一时刻只允许对一个工位持续操作
    const int nextTarget = nmk::FindTargetStation(
        stations_, playerX_, playerZ_, faceX_, faceZ_);
    bool needRefreshVisuals = (nextTarget != selectedStationIndex_);
    selectedStationIndex_ = nextTarget;

    const bool facingSink =
        selectedStationIndex_ >= 0 &&
        selectedStationIndex_ < static_cast<int>(stations_.size()) &&
        stations_[selectedStationIndex_].kind == nmk::StationKind::WashSink;
    const bool washHeld =
        workKeyDown_ && facingSink && (plateSystem_.sinkPlate() != nmk::kInvalidPlateId);

    // F 根据面前工位决定用途。松开或走远只停止推进，进度留在工位上。
    const bool wasCut = board_.IsCut();
    const bool cutting = workKeyDown_ && handKind_ == HandKind::None &&
        nextTarget >= 0 && stations_[nextTarget].kind == nmk::StationKind::CuttingBoard;
    board_.Update(stepDt, cutting);
    if (!wasCut && board_.IsCut())
    {
        feedbackText_ = PieceName(board_.Peek()->parts[0]) + "已切好，按 E 取走。";
        needRefreshVisuals = true;
    }

    for (int i = 0; i < 2; ++i)
    {
        auto& wok = woks_[i];
        const bool ready = wok.AllCooked();
        const bool burnt = wok.HasBurnt();
        wok.Update(stepDt);
        if ((!ready && wok.AllCooked()) || (!burnt && wok.HasBurnt()))
        {
            feedbackText_ = std::to_string(i + 1) + nmk::HeaterSuffix(level_) +
                (wok.HasBurnt() ? "烧焦了，可持净盘取出，焦食不能交单。" : "已全熟，及时取出！");
            needRefreshVisuals = true;
        }
    }

    plateSystem_.update(stepDt, washHeld);
    const auto previous = returnQueue_.size();
    syncReturnedPlates();
    if (returnQueue_.size() != previous) needRefreshVisuals = true;

    // 检查是否正在等待洗盘满 3 秒以同步水槽白盘颜色
    const nmk::PlateId sinkId = plateSystem_.sinkPlate();
    if (washHeld && sinkId != nmk::kInvalidPlateId &&
        plateSystem_.washProgress(sinkId) >= plateSystem_.washDuration())
    {
        needRefreshVisuals = true;
    }

    if (usedStation) feedbackText_ = actionMessage; // 交互反馈优先于同帧的自动回收通知
    if (expired)
    {
        // 与有效交单同时发生时，仍要告诉玩家本次操作的结果。
        if (usedStation) feedbackText_ += "  有订单超时。";
        else feedbackText_ = "有订单超时，已移除。请核对剩余订单。";
        needRefreshVisuals = true;
    }
    if (needRefreshVisuals)
    {
        refreshVisuals();
    }
    refreshProgressBars();
}

void GameScene::syncReturnedPlates()
{
    for (std::size_t id = 0; id < plateLocations_.size(); ++id)
    {
        const nmk::PlateId pid = static_cast<nmk::PlateId>(id);
        if (plateLocations_[id] == PlateLocation::AwaitingReturn &&
            plateSystem_.state(pid) == nmk::PlateState::Dirty)
        {
            plateLocations_[id] = PlateLocation::InReturn;
            returnQueue_.push_back(pid);
            feedbackText_ = "脏盘已回收，取走后放到水槽洗净。";
        }
    }
}

void GameScene::handleInteract()
{
    selectedStationIndex_ = nmk::FindTargetStation(
        stations_, playerX_, playerZ_, faceX_, faceZ_);
    if (selectedStationIndex_ < 0 ||
        selectedStationIndex_ >= static_cast<int>(stations_.size()))
    {
        feedbackText_ = "请靠近并面向要操作的工位。";
        refreshVisuals();
        return;
    }

    const nmk::StationCell& target = stations_[selectedStationIndex_];
    switch (target.kind)
    {
    case nmk::StationKind::EggCrate:
    case nmk::StationKind::RiceBin:
    case nmk::StationKind::PepperBin:
    case nmk::StationKind::MushroomBin:
    case nmk::StationKind::BeefBox:
        takeIngredient(target.kind);
        break;
    case nmk::StationKind::CuttingBoard:
        interactWithBoard();
        break;
    case nmk::StationKind::Grill:
    case nmk::StationKind::Wok:
        interactWithWok(target.subIndex);
        break;
    case nmk::StationKind::PlateRack:
        interactWithPlateRack();
        break;
    case nmk::StationKind::PlatingStation:
        interactWithPlatingStation();
        break;
    case nmk::StationKind::ServingCounter:
        interactWithServingCounter();
        break;
    case nmk::StationKind::DirtyReturn:
        interactWithDirtyReturn();
        break;
    case nmk::StationKind::WashSink:
        interactWithWashSink();
        break;
    case nmk::StationKind::TrashBin:
        interactWithTrashBin();
        break;
    case nmk::StationKind::EmptyTable:
        interactWithEmptyTable(target.subIndex);
        break;
    }

    refreshVisuals();
    refreshProgressBars();
}

// 三种原料共用空手检查，具体物品由 B 的供给工位写入。
void GameScene::takeIngredient(nmk::StationKind kind)
{
    if (handKind_ != HandKind::None)
    {
        feedbackText_ = "双手已满，先把东西放到空桌上。";
        return;
    }
    nmk::FoodResult result = nmk::FoodResult::InvalidFood;
    if (kind == nmk::StationKind::EggCrate) result = eggCrate_.Take(heldFood_);
    if (kind == nmk::StationKind::RiceBin) result = riceBin_.Take(heldFood_);
    if (kind == nmk::StationKind::BeefBox) result = beefBox_.Take(heldFood_);
    if (kind == nmk::StationKind::PepperBin || kind == nmk::StationKind::MushroomBin)
    {
        heldFood_ = nmk::MakePiece(kind == nmk::StationKind::PepperBin
            ? nmk::IngredientId::Pepper : nmk::IngredientId::Mushroom);
        result = nmk::FoodResult::Ok;
    }
    if (result == nmk::FoodResult::Ok)
    {
        handKind_ = HandKind::Food;
        if (nmk::RuleOf(heldFood_.parts[0].id).requiresCut)
            feedbackText_ = DescribeFoodItem(heldFood_) + "先放到砧板上，按住 F 切配。";
        else
            feedbackText_ = "已取" + DescribeFoodItem(heldFood_) +
                (level_ == nmk::LevelId::Grill ? "，到烤位按 E 加料。" : "，到锅前按 E 下锅。");
    }
}

void GameScene::interactWithBoard()
{
    if (handKind_ == HandKind::Plate)
    {
        feedbackText_ = "请先放下盘子，砧板用来切配食材。";
        return;
    }
    if (handKind_ == HandKind::Food)
    {
        // Put 只复制，确认成功后由场景清手。失败时食材仍在手里。
        if (board_.Put(heldFood_) != nmk::FoodResult::Ok)
        {
            if (!board_.IsEmpty()) feedbackText_ = "砧板已占用，先取走上面的食材。";
            else feedbackText_ = level_ == nmk::LevelId::Grill
                ? "砧板可以切生牛肉和生香菇。" : "只能切整块生牛肉。";
            return;
        }
        heldFood_ = nmk::Item{};
        handKind_ = HandKind::None;
        feedbackText_ = "面对砧板按住 F 切丁，切完按 E 取回。";
        return;
    }
    if (board_.Take(heldFood_) == nmk::FoodResult::Ok)
    {
        handKind_ = HandKind::Food;
        feedbackText_ = "取回" + DescribeFoodItem(heldFood_);
    }
    else feedbackText_ = "砧板是空的，先去取需要切配的食材。";
}

void GameScene::interactWithWok(int wokIndex)
{
    if (wokIndex < 0 || wokIndex >= static_cast<int>(woks_.size()))
    {
        return;
    }
    nmk::WokStation& wok = woks_[wokIndex];
    const std::string wokName = std::to_string(wokIndex + 1) + nmk::HeaterSuffix(level_);

    if (handKind_ == HandKind::Plate)
    {
        const auto* food = wok.Peek();
        if (food == nullptr)
            feedbackText_ = wokName + "里没有食材。";
        else if (tryPlateFood(heldPlateId_, *food))
            wok.Clear(); // 成功后才移走源食材，盘子仍在手中。
        return;
    }

    if (handKind_ == HandKind::Food)
    {
        const nmk::FoodResult result = wok.Put(heldFood_);
        if (result == nmk::FoodResult::Ok)
        {
            heldFood_ = nmk::Item{};
            handKind_ = HandKind::None;
            feedbackText_ = wokName + "已加料，注意每份食材的火候。";
        }
        else if (result == nmk::FoodResult::DuplicateIngredient)
            feedbackText_ = wokName + "里已有这种食材，每种只放一份。";
        else if (result == nmk::FoodResult::WokFull)
            feedbackText_ = wokName + "已满，最多放三份食材。";
        else if (wok.HasBurnt())
            feedbackText_ = wokName + "里有焦料，先取出丢掉。";
        else if (heldFood_.parts[0].id == nmk::IngredientId::Beef &&
                 heldFood_.parts[0].cut == nmk::CutState::Whole)
            feedbackText_ = "整块牛肉不能下锅，先到砧板切丁。";
        else if (heldFood_.parts[0].id == nmk::IngredientId::Mushroom &&
                 heldFood_.parts[0].cut == nmk::CutState::Whole)
            feedbackText_ = "整朵香菇不能烤，先到砧板切好。";
        else
            feedbackText_ = "不能再次加热，熟食请装盘，焦料请丢弃。";
        return;
    }

    // 空手取出整锅，未全熟时保留累计受热时间。
    const nmk::FoodResult result = wok.Take(heldFood_);
    if (result == nmk::FoodResult::Ok)
    {
        handKind_ = HandKind::Food;
        feedbackText_ = "从" + wokName + "取出" + DescribeFoodItem(heldFood_);
    }
    else
    {
        feedbackText_ = wokName + "里没有食材。";
    }
}

void GameScene::interactWithPlateRack()
{
    if (handKind_ == HandKind::Food)
    {
        feedbackText_ = "先把手里的食材放下。";
        return;
    }

    // 阶段三闭环二：手里多余的净空盘（必须为 Free 且 0 件）允许对盘架按 E 退回
    if (handKind_ == HandKind::Plate)
    {
        if (plateSystem_.state(heldPlateId_) == nmk::PlateState::Free &&
            plateSystem_.itemCount(heldPlateId_) == 0)
        {
            const nmk::PlateId returnedId = heldPlateId_;
            plateLocations_[returnedId] = PlateLocation::OnRack;
            heldPlateId_ = nmk::kInvalidPlateId;
            handKind_ = HandKind::None;
            feedbackText_ = "已归还净盘。";
        }
        else
        {
            feedbackText_ = "只能归还空的净盘。";
        }
        return;
    }

    std::vector<nmk::PlateId> rackIds;
    for (std::size_t id = 0; id < plateLocations_.size(); ++id)
    {
        if (plateLocations_[id] == PlateLocation::OnRack)
        {
            rackIds.push_back(static_cast<nmk::PlateId>(id));
        }
    }

    nmk::PlateId pickedId = nmk::kInvalidPlateId;
    const nmk::PlateResult result = plateSystem_.pickFromRack(
        rackIds.empty() ? nullptr : rackIds.data(), rackIds.size(), &pickedId);
    if (result == nmk::PlateResult::Ok)
    {
        plateLocations_[pickedId] = PlateLocation::InHand;
        handKind_ = HandKind::Plate;
        heldPlateId_ = pickedId;
        feedbackText_ = "取到净盘，可面对锅或有菜的桌子按 E 装盘。";
    }
    else
    {
        feedbackText_ = "没有净盘了，请到回收台取盘清洗。";
    }
}

bool GameScene::tryPlateFood(nmk::PlateId plateId, const nmk::Item& food)
{
    if (!plateSystem_.isValidId(plateId))
    {
        feedbackText_ = "装盘台缺净盘，可先把菜放在空桌上。";
        return false;
    }

    const auto state = plateSystem_.state(plateId);
    if (state != nmk::PlateState::Free)
    {
        feedbackText_ = state == nmk::PlateState::Loaded
            ? "盘子已经装菜了。" : "装盘需要空的净盘。";
        return false;
    }

    // 一份食材里有焦料，整份标为焦食，不会匹配任何有效订单。
    // === [本步新增：第六阶段操作提示] begin ===
    if (HasBurntIngredient(food))
    // === [本步新增：第六阶段操作提示] end ===
    {
        const auto tag = nmk::MakeTag(nmk::DishId::BurntFood, nmk::CookState::Burnt);
        if (plateSystem_.tryPlate(plateId, tag) != nmk::PlateResult::Ok)
        {
            feedbackText_ = "装盘失败，食材留在原处。";
            return false;
        }
        feedbackText_ = "焦食已装盘，不能交单，可去垃圾桶倒掉。";
        return true;
    }

    const auto match = nmk::CheckRecipe(food);
    if (match.result != nmk::RecipeResult::Ok)
    {
        feedbackText_ = match.result == nmk::RecipeResult::RawIngredient
            ? "食材还没全熟，请放回原加工位继续加热。"
            : "配方不符，请对照订单中的原料和切配说明。";
        return false;
    }

    // 使用副本，让取菜位置在装盘成功后自行清除，失败时保留原样。
    nmk::Item serving = food;
    if (nmk::PlatingStation::PlateDishOnPlate(plateId, serving, match.dish, plateSystem_)
        != nmk::PlatingResult::Ok)
    {
        feedbackText_ = "装盘失败，食材留在原处。";
        return false;
    }

    feedbackText_ = std::string(DishName(match.dish)) +
        (handKind_ == HandKind::Plate ? "已装盘，可去出餐口。" : "已装盘，再按 E 端起。");
    return true;
}

void GameScene::plateHeldFood(nmk::PlateId plateId)
{
    if (tryPlateFood(plateId, heldFood_))
    {
        heldFood_ = nmk::Item{};
        handKind_ = HandKind::None;
    }
}

void GameScene::interactWithPlatingStation()
{
    if (handKind_ == HandKind::Plate)
    {
        const nmk::PlatingResult result = platingStation_.PlacePlate(heldPlateId_, plateSystem_);
        if (result == nmk::PlatingResult::Ok)
        {
            const nmk::PlateId placedId = heldPlateId_;
            plateLocations_[placedId] = PlateLocation::AtPlating;
            heldPlateId_ = nmk::kInvalidPlateId;
            handKind_ = HandKind::None;
            feedbackText_ = "净盘已放好，拿熟食来装盘。";
        }
        else
        {
            feedbackText_ = "需要空的装盘台和一只净盘。";
        }
        return;
    }

    if (handKind_ == HandKind::Food)
    {
        plateHeldFood(platingStation_.PlateOnStation());
        return;
    }

    nmk::PlateId takenId = nmk::kInvalidPlateId;
    const nmk::PlatingResult result = platingStation_.TakePlate(takenId);
    if (result == nmk::PlatingResult::Ok)
    {
        heldPlateId_ = takenId;
        plateLocations_[takenId] = PlateLocation::InHand;
        handKind_ = HandKind::Plate;
        feedbackText_ = "已拿起" + DescribePlate(takenId, plateSystem_);
    }
    else
    {
        feedbackText_ = "装盘台上没有盘子。";
    }
}

void GameScene::interactWithServingCounter()
{
    // 运行顺序：按 E → handleInteract 确认是出餐口 → 本函数 → C 核对并消单 → A 更新盘位置 → 入口刷新画面。
    if (handKind_ != HandKind::Plate || heldPlateId_ == nmk::kInvalidPlateId)
    {
        feedbackText_ = "请先装盘，端着成品到出餐口。";
        return;
    }
    const int oldScore = orderBook_.score();
    const auto result = orderBook_.tryServe(heldPlateId_, plateSystem_);
    if (result == nmk::OrderResult::Ok)
    {
        // 分数只从 C 读取。原盘进入回收流程，不能同时留在手里。
        plateLocations_[heldPlateId_] = PlateLocation::AwaitingReturn;
        heldPlateId_ = nmk::kInvalidPlateId;
        handKind_ = HandKind::None;
        ++servedCount_;
        feedbackText_ = "出餐成功  +" + std::to_string(orderBook_.score() - oldScore) +
                        " 分，餐盘将在 3 秒后回收。";
    }
    else if (nmk::TagCook(plateSystem_.item(heldPlateId_, 0)) == nmk::CookState::Burnt)
        feedbackText_ = "焦食不能交单，未得分。请到垃圾桶倒掉。";
    else if (result == nmk::OrderResult::PlateNotLoaded)
        feedbackText_ = "这只盘子没有装菜。";
    else
        feedbackText_ = "没有匹配的有效订单，未得分。可暂放或去垃圾桶倒菜。";
}

void GameScene::interactWithDirtyReturn()
{
    if (handKind_ != HandKind::None)
    {
        feedbackText_ = "先腾出手再拿脏盘。";
        return;
    }
    if (returnQueue_.empty())
    {
        feedbackText_ = "回收台上暂无脏盘。";
        return;
    }

    const nmk::PlateId dirtyId = returnQueue_.front();
    returnQueue_.pop_front();
    plateLocations_[dirtyId] = PlateLocation::InHand;
    heldPlateId_ = dirtyId;
    handKind_ = HandKind::Plate;
    feedbackText_ = "拿到脏盘，去旁边的水槽按 E 放下。";
}

void GameScene::interactWithWashSink()
{
    if (handKind_ == HandKind::Food)
    {
        feedbackText_ = "水槽只能放脏盘。";
        return;
    }

    if (handKind_ == HandKind::Plate)
    {
        const nmk::PlateResult result = plateSystem_.tryBeginWash(heldPlateId_);
        if (result == nmk::PlateResult::Ok)
        {
            const nmk::PlateId sinkId = heldPlateId_;
            plateLocations_[sinkId] = PlateLocation::InSink;
            heldPlateId_ = nmk::kInvalidPlateId;
            handKind_ = HandKind::None;
            feedbackText_ = "面对水槽按住 F 洗盘，洗净后按 E 取走。";
        }
        else
        {
            feedbackText_ = "请确认水槽空闲，手中拿的是脏盘。";
        }
        return;
    }

    const nmk::PlateId sinkId = plateSystem_.sinkPlate();
    if (sinkId == nmk::kInvalidPlateId)
    {
        feedbackText_ = "水槽是空的，请先放入脏盘。";
        return;
    }

    const nmk::PlateResult result = plateSystem_.tryFinishWash(sinkId);
    if (result == nmk::PlateResult::Ok)
    {
        plateLocations_[sinkId] = PlateLocation::InHand;
        heldPlateId_ = sinkId;
        handKind_ = HandKind::Plate;
        feedbackText_ = "洗好了！可直接装盘或放回净盘架。";
    }
    else if (result == nmk::PlateResult::WashNotFinished)
    {
        feedbackText_ = "还没洗好，请面向水槽继续按住 F。";
    }
    else
    {
        feedbackText_ = "请确认水槽空闲，手中拿的是脏盘。";
    }
}

void GameScene::interactWithTrashBin()
{
    if (handKind_ == HandKind::Plate)
    {
        // 倒菜不会销毁盘子。脏盘仍在手里，可直接拿去洗。
        if (plateSystem_.tryDiscardDish(heldPlateId_) == nmk::PlateResult::Ok)
            feedbackText_ = "已倒掉盘中菜，请将手里的脏盘带到水槽。";
        else feedbackText_ = "空盘不能丢弃，请归还净盘或清洗脏盘。";
        return;
    }
    if (handKind_ == HandKind::None)
    {
        feedbackText_ = "手里没有可丢弃的食物。";
        return;
    }

    const std::string discardedName = DescribeFoodItem(heldFood_);
    const nmk::FoodResult result = trashBin_.Discard(heldFood_);
    if (result == nmk::FoodResult::Ok)
    {
        handKind_ = HandKind::None;
        feedbackText_ = "已丢弃" + discardedName;
    }
    else
    {
        feedbackText_ = "无法丢弃这份食物。";
    }
}

void GameScene::interactWithEmptyTable(int tableIndex)
{
    if (tableIndex < 0 || tableIndex >= static_cast<int>(emptyTables_.size()))
    {
        return;
    }

    nmk::EmptyTable& table = emptyTables_[tableIndex];
    nmk::PlateId& tablePlateId = tablePlateIds_[tableIndex];
    const std::string tableName = std::to_string(tableIndex + 1) + " 号桌";

    if (handKind_ == HandKind::Food)
    {
        if (tablePlateId != nmk::kInvalidPlateId)
        {
            plateHeldFood(tablePlateId);
            return;
        }
        const std::string foodName = DescribeFoodItem(heldFood_);
        const nmk::FoodResult result = table.Put(heldFood_);
        if (result == nmk::FoodResult::Ok)
        {
            heldFood_ = nmk::Item{};
            handKind_ = HandKind::None;
            feedbackText_ = "已把" + foodName + "放在" + tableName;
        }
        else
        {
            feedbackText_ = tableName + "已有物品，先腾空桌面。";
        }
        return;
    }

    if (handKind_ == HandKind::Plate)
    {
        if (const auto* food = table.Peek())
        {
            if (tryPlateFood(heldPlateId_, *food))
                table.Clear();
            return;
        }
        if (tablePlateId != nmk::kInvalidPlateId)
        {
            feedbackText_ = tableName + "已有物品，先腾空桌面。";
            return;
        }

        const nmk::PlateId placedId = heldPlateId_;
        tablePlateId = placedId;
        plateLocations_[placedId] = PlateLocation::OnTable;
        heldPlateId_ = nmk::kInvalidPlateId;
        handKind_ = HandKind::None;
        feedbackText_ = "已把餐盘放在" + tableName;
        if (plateSystem_.state(placedId) == nmk::PlateState::Free)
            feedbackText_ += "，拿熟菜来按 E 装盘。";
        return;
    }

    if (!table.IsEmpty())
    {
        const nmk::FoodResult result = table.Take(heldFood_);
        if (result == nmk::FoodResult::Ok)
        {
            handKind_ = HandKind::Food;
            feedbackText_ = "已取走" + DescribeFoodItem(heldFood_);
        }
        else
        {
            feedbackText_ = "暂时无法取走桌上的物品。";
        }
        return;
    }

    if (tablePlateId != nmk::kInvalidPlateId)
    {
        const nmk::PlateId takenId = tablePlateId;
        heldPlateId_ = takenId;
        tablePlateId = nmk::kInvalidPlateId;
        plateLocations_[takenId] = PlateLocation::InHand;
        handKind_ = HandKind::Plate;
        feedbackText_ = "已拿起" + DescribePlate(takenId, plateSystem_);
        return;
    }

    feedbackText_ = tableName + "是空的。";
}

bool GameScene::checkPlateConservation(std::size_t& outRack,
                                       std::size_t& outHand,
                                       std::size_t& outTable,
                                       std::size_t& outPlating,
                                       std::size_t& outAwaiting,
                                       std::size_t& outReturn,
                                       std::size_t& outSink) const
{
    outRack = 0;
    outHand = 0;
    outTable = 0;
    outPlating = 0;
    outAwaiting = 0;
    outReturn = 0;
    outSink = 0;

    for (PlateLocation loc : plateLocations_)
    {
        switch (loc)
        {
        case PlateLocation::OnRack:
            ++outRack;
            break;
        case PlateLocation::InHand:
            ++outHand;
            break;
        case PlateLocation::OnTable:
            ++outTable;
            break;
        case PlateLocation::AtPlating:
            ++outPlating;
            break;
        case PlateLocation::AwaitingReturn:
            ++outAwaiting;
            break;
        case PlateLocation::InReturn:
            ++outReturn;
            break;
        case PlateLocation::InSink:
            ++outSink;
            break;
        }
    }

    const std::size_t total = outRack + outHand + outTable + outPlating +
                              outAwaiting + outReturn + outSink;
    return total == plateSystem_.plateCount() && plateSystem_.checkInvariants();
}

void GameScene::refreshVisuals()
{
    // 1. 厨师手持 3D 挂件
    const bool showHandFood = (handKind_ == HandKind::Food);
    const bool showHandPlate = (handKind_ == HandKind::Plate && heldPlateId_ != nmk::kInvalidPlateId);
    const bool showHandEgg = showHandPlate && ShowDish(heldPlateId_, plateSystem_, handEggWhiteNode_, handEggYolkNode_);

    // 阶段7 小样：单件青椒使用独立模型；其余食物暂时继续用球形占位。
    cocos2d::Sprite3D* pepperNode = nullptr;
    if (showHandFood && heldFood_.count == 1 && heldFood_.parts[0].id == nmk::IngredientId::Pepper)
    {
        const nmk::FoodPiece& piece = heldFood_.parts[0];
        if (piece.cook == nmk::CookState::Burnt)
        {
            pepperNode = handPepperBurntNode_;
        }
        else if (piece.cook == nmk::CookState::Cooked)
        {
            pepperNode = handPepperCookedNode_;
        }
        else if (piece.cut == nmk::CutState::Cuted)
        {
            pepperNode = handPepperCutNode_;
        }
        else
        {
            pepperNode = handPepperWholeNode_;
        }
    }
    const bool showPepper = (pepperNode != nullptr);
    if (handPepperWholeNode_ != nullptr) handPepperWholeNode_->setVisible(pepperNode == handPepperWholeNode_);
    if (handPepperCutNode_ != nullptr) handPepperCutNode_->setVisible(pepperNode == handPepperCutNode_);
    if (handPepperCookedNode_ != nullptr) handPepperCookedNode_->setVisible(pepperNode == handPepperCookedNode_);
    if (handPepperBurntNode_ != nullptr) handPepperBurntNode_->setVisible(pepperNode == handPepperBurntNode_);

    if (handFoodNode_ != nullptr)
    {
        handFoodNode_->setVisible(showHandFood && !showPepper);
        if (showHandFood && !showPepper)
        {
            handFoodNode_->setColor(ColorForFoodItem(heldFood_));
        }
    }
    if (handPlateNode_ != nullptr)
    {
        handPlateNode_->setVisible(showHandPlate);
        if (showHandPlate)
        {
            handPlateNode_->setColor(ColorForPlate(heldPlateId_, plateSystem_));
        }
    }
    if (handEggWhiteNode_ != nullptr)
    {
        handEggWhiteNode_->setVisible(showHandEgg);
    }
    if (handEggYolkNode_ != nullptr)
    {
        handEggYolkNode_->setVisible(showHandEgg);
    }

    // 2. 6 张空桌 3D 挂件
    for (std::size_t i = 0; i < tableVisuals_.size(); ++i)
    {
        const TableVisualNodes& nodes = tableVisuals_[i];
        const nmk::Item* food = emptyTables_[i].Peek();
        const nmk::PlateId pid = tablePlateIds_[i];
        const bool hasPlate = (pid != nmk::kInvalidPlateId);
        const bool hasEgg = hasPlate && ShowDish(pid, plateSystem_, nodes.eggWhite, nodes.eggYolk);

        if (nodes.food != nullptr)
        {
            nodes.food->setVisible(food != nullptr);
            if (food != nullptr)
            {
                nodes.food->setColor(ColorForFoodItem(*food));
            }
        }
        if (nodes.plate != nullptr)
        {
            nodes.plate->setVisible(hasPlate);
            if (hasPlate)
            {
                nodes.plate->setColor(ColorForPlate(pid, plateSystem_));
            }
        }
        if (nodes.eggWhite != nullptr)
        {
            nodes.eggWhite->setVisible(hasEgg);
        }
        if (nodes.eggYolk != nullptr)
        {
            nodes.eggYolk->setVisible(hasEgg);
        }
    }

    if (boardFood_)
    {
        boardFood_->setVisible(!board_.IsEmpty());
        boardFood_->setScaleY(board_.IsCut() ? 0.08f : 0.16f);
        boardFood_->setColor(board_.IsCut() ? cocos2d::Color3B(247, 148, 97)
                                           : cocos2d::Color3B(185, 64, 48));
    }
    // 3. 2 口炒锅锅内食材颜色
    for (int i = 0; i < 2; ++i)
    {
        if (wokFoodNodes_[i] != nullptr)
        {
            const nmk::Item* p = woks_[i].Peek();
            wokFoodNodes_[i]->setVisible(p != nullptr);
            if (p != nullptr)
            {
                wokFoodNodes_[i]->setColor(ColorForFoodItem(*p));
            }
        }
    }

    // 4. 装盘台盘与菜
    const nmk::PlateId platingId = platingStation_.PlateOnStation();
    const bool hasPlatingPlate = (platingId != nmk::kInvalidPlateId);
    const bool hasPlatingEgg = hasPlatingPlate && ShowDish(platingId, plateSystem_, platingEggWhiteNode_, platingEggYolkNode_);
    if (platingPlateNode_ != nullptr)
    {
        platingPlateNode_->setVisible(hasPlatingPlate);
        if (hasPlatingPlate)
        {
            platingPlateNode_->setColor(ColorForPlate(platingId, plateSystem_));
        }
    }
    if (platingEggWhiteNode_ != nullptr)
    {
        platingEggWhiteNode_->setVisible(hasPlatingEgg);
    }
    if (platingEggYolkNode_ != nullptr)
    {
        platingEggYolkNode_->setVisible(hasPlatingEgg);
    }

    // 5. 净盘架、脏盘回收台堆叠盘与水槽盘
    std::size_t rack = 0, hand = 0, table = 0, plating = 0, awaiting = 0, ret = 0, sink = 0;
    const bool conserved = checkPlateConservation(
        rack, hand, table, plating, awaiting, ret, sink);

    for (std::size_t i = 0; i < rackPlateNodes_.size(); ++i)
    {
        if (rackPlateNodes_[i] != nullptr)
        {
            rackPlateNodes_[i]->setVisible(i < rack);
        }
    }
    for (std::size_t i = 0; i < returnPlateNodes_.size(); ++i)
    {
        if (returnPlateNodes_[i] != nullptr)
        {
            returnPlateNodes_[i]->setVisible(i < returnQueue_.size());
        }
    }
    const nmk::PlateId sinkId = plateSystem_.sinkPlate();
    if (sinkPlateNode_ != nullptr)
    {
        sinkPlateNode_->setVisible(sinkId != nmk::kInvalidPlateId);
        if (sinkId != nmk::kInvalidPlateId)
        {
            const bool done = plateSystem_.washProgress(sinkId) >= plateSystem_.washDuration();
            sinkPlateNode_->setColor(done ? cocos2d::Color3B(240, 238, 216)
                                          : cocos2d::Color3B(156, 134, 98));
        }
    }

    // 6. 单工位高亮指示标
    const bool hasTarget = (selectedStationIndex_ >= 0 &&
                            selectedStationIndex_ < static_cast<int>(stations_.size()));
    if (markerBall_ != nullptr)
    {
        markerBall_->setVisible(hasTarget);
    }
    if (markerRing_ != nullptr)
    {
        markerRing_->setVisible(hasTarget);
    }
    if (hasTarget)
    {
        const nmk::StationCell& target = stations_[selectedStationIndex_];
        if (markerBall_ != nullptr)
        {
            markerBall_->setPosition3D(
                {static_cast<float>(target.col), 1.25f, static_cast<float>(target.row)});
        }
        if (markerRing_ != nullptr)
        {
            markerRing_->setPosition3D(
                {static_cast<float>(target.col), 0.65f, static_cast<float>(target.row)});
        }
    }

    // 场景只管理位置。积分和剩余时间由 HUD 读取对应系统。
    topHudLabel_->setString(!conserved ? "餐盘数量异常" : !selfCheckSummary_.empty() ?
        "模块自检失败" : "净盘 " + std::to_string(rack) + "    回收 " + std::to_string(ret) +
        "    已交 " + std::to_string(servedCount_));

    if (bottomStatusLabel_ != nullptr)
    {
        std::string handStr = "手持   空";
        if (handKind_ == HandKind::Food)
        {
            handStr = "手持   " + DescribeFoodItem(heldFood_);
        }
        else if (handKind_ == HandKind::Plate)
        {
            handStr = "手持   " + DescribePlate(heldPlateId_, plateSystem_);
        }

        // === [本步新增：第六阶段操作提示] begin ===
        const bool holdingCleanPlate = handKind_ == HandKind::Plate &&
            plateSystem_.state(heldPlateId_) == nmk::PlateState::Free;
        // === [本步新增：第六阶段操作提示] end ===
        std::string targetStr = "附近无工位";
        if (hasTarget)
        {
            const nmk::StationCell& target = stations_[selectedStationIndex_];
            targetStr = "面向   " + std::string(nmk::StationName(target.kind));
            if (target.kind == nmk::StationKind::EmptyTable)
            {
                targetStr += " #" + std::to_string(target.subIndex + 1);
                if (!emptyTables_[target.subIndex].IsEmpty())
                {
                    // === [本步新增：第六阶段操作提示] begin ===
                    const auto& food = *emptyTables_[target.subIndex].Peek();
                    targetStr += " [" + DescribeFoodItem(food) + "]";
                    if (holdingCleanPlate && IsPlateable(food))
                        targetStr += "  E 装盘";
                    // === [本步新增：第六阶段操作提示] end ===
                }
                else if (tablePlateIds_[target.subIndex] != nmk::kInvalidPlateId)
                {
                    targetStr += " [" + DescribePlate(tablePlateIds_[target.subIndex], plateSystem_) + "]";
                    if (handKind_ == HandKind::Food &&
                        // === [本步新增：第六阶段操作提示] begin ===
                        plateSystem_.state(tablePlateIds_[target.subIndex]) == nmk::PlateState::Free &&
                        IsPlateable(heldFood_))
                        targetStr += "  E 装盘";
                        // === [本步新增：第六阶段操作提示] end ===
                }
                else
                {
                    targetStr += " [空]";
                }
            }
            else if (target.kind == nmk::StationKind::CuttingBoard)
            {
                targetStr += board_.IsEmpty() ? " [空]" : board_.IsCut() ? " [已切好]" : " [按住 F 切丁]";
            }
            else if (target.kind == nmk::StationKind::Wok || target.kind == nmk::StationKind::Grill)
            {
                targetStr += " #" + std::to_string(target.subIndex + 1);
                const nmk::Item* p = woks_[target.subIndex].Peek();
                // 左右面板显示逐项熟度，底栏只列原料，避免和火候进度不同步。
                targetStr += " [";
                if (p == nullptr) targetStr += "空";
                else for (int j = 0; j < p->count; ++j)
                {
                    if (j > 0) targetStr += "+";
                    targetStr += PieceName(p->parts[j]);
                }
                targetStr += "]";
                // === [本步新增：第六阶段操作提示] begin ===
                if (p != nullptr && holdingCleanPlate && IsPlateable(*p))
                    targetStr += "  E 装盘";
                // === [本步新增：第六阶段操作提示] end ===
            }
            else if (target.kind == nmk::StationKind::PlatingStation)
            {
                targetStr += platingStation_.HasPlate()
                                 ? (" [" + DescribePlate(platingStation_.PlateOnStation(), plateSystem_) + "]")
                                 : " [空]";
                // === [本步新增：第六阶段操作提示] begin ===
                if (handKind_ == HandKind::Food && platingStation_.HasPlate() &&
                    plateSystem_.state(platingStation_.PlateOnStation()) == nmk::PlateState::Free &&
                    IsPlateable(heldFood_))
                    targetStr += "  E 装盘";
                // === [本步新增：第六阶段操作提示] end ===
            }
            else if (target.kind == nmk::StationKind::DirtyReturn)
            {
                targetStr += returnQueue_.empty()
                                 ? " [空]"
                                 : (" [下一只 #" + std::to_string(returnQueue_.front()) + "]");
            }
            else if (target.kind == nmk::StationKind::WashSink)
            {
                targetStr += (sinkId != nmk::kInvalidPlateId)
                                 ? (" [#" + std::to_string(sinkId) + " 按住 F]")
                                 : " [空]";
            }
            else if (target.kind == nmk::StationKind::PlateRack)
            {
                targetStr += " [" + std::to_string(rack) + " 只净盘]";
            }
        }
        bottomStatusLabel_->setString(handStr + "     /     " + targetStr);
        // 两组多料组合同时出现时也要让文字留在状态栏内。
        const float width = bottomStatusLabel_->getContentSize().width;
        bottomStatusLabel_->setScale(width > 680 ? 680.0f / width : 1.0f);
    }

    if (feedbackLabel_ != nullptr)
    {
        feedbackLabel_->setString(feedbackText_);
        const float width = feedbackLabel_->getContentSize().width;
        feedbackLabel_->setScale(width > 665 ? 665.0f / width : 1.0f);
    }
}
