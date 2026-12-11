#include "World/GameScene.h"

#include "Gameplay/FoodRules.h"
#include "Gameplay/FoodSelfCheck.h"
#include "Gameplay/FoodTypes.h"
#include "Gameplay/FriedEggSelfCheck.h"
#include "Gameplay/PickupSelfCheck.h"
#include "Plates/PlateSelfCheck.h"
// === [本步新增：阶段3收尾：接入C订单与统一计分] begin ===
#include "Plates/OrderSelfCheck.h" // 引入 C 的订单自检，开局一并验证订单与洗盘规则
// === [本步新增：阶段3收尾：接入C订单与统一计分] end ===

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

// 统一将 B 的 Item 转成简明英文名，供手持、桌面与锅提示共用
std::string DescribeFoodItem(const nmk::Item& item)
{
    if (item.IsEmpty())
    {
        return "Empty";
    }
    if (item.kind == nmk::Item::Kind::Dish && item.dish == nmk::DishId::FriedEgg)
    {
        return "Fried Egg";
    }
    if (item.kind == nmk::Item::Kind::Piece && item.count >= 1 &&
        item.parts[0].id == nmk::IngredientId::Egg)
    {
        const nmk::FoodPiece& p = item.parts[0];
        if (p.cook == nmk::CookState::Burnt)
        {
            return "Burnt Egg";
        }
        if (p.cook == nmk::CookState::Cooked)
        {
            return "Cooked Egg";
        }
        if (p.heatSeconds > 0.05f)
        {
            return "Half-Cooked Egg";
        }
        return "Raw Egg";
    }
    return "Food";
}

// 统一按食材熟度返回 3D 模型着色：生白/半熟淡黄/熟金黄/焦炭黑
cocos2d::Color3B ColorForFoodItem(const nmk::Item& item)
{
    if (item.kind == nmk::Item::Kind::Dish)
    {
        return cocos2d::Color3B(255, 204, 64);
    }
    if (item.count >= 1)
    {
        const nmk::FoodPiece& p = item.parts[0];
        if (p.cook == nmk::CookState::Burnt)
        {
            return cocos2d::Color3B(48, 40, 38);
        }
        if (p.cook == nmk::CookState::Cooked)
        {
            return cocos2d::Color3B(255, 200, 60);
        }
        if (p.heatSeconds > 0.05f)
        {
            return cocos2d::Color3B(248, 224, 148);
        }
    }
    return cocos2d::Color3B(255, 244, 214);
}

// 按 C 的 PlateSystem 状态返回盘子描述
std::string DescribePlate(nmk::PlateId id, const nmk::PlateSystem& plates)
{
    if (!plates.isValidId(id))
    {
        return "Invalid Plate";
    }
    const nmk::PlateState state = plates.state(id);
    const std::string suffix = "#" + std::to_string(id);
    switch (state)
    {
    case nmk::PlateState::Free:
        return "Clean Plate " + suffix;
    case nmk::PlateState::Loaded:
        if (plates.itemCount(id) == 1 &&
            plates.item(id, 0) == nmk::MakeTag(nmk::DishId::FriedEgg, nmk::CookState::Cooked))
        {
            return "Fried Egg Plate " + suffix;
        }
        return "Loaded Plate " + suffix;
    case nmk::PlateState::AwaitingReturn:
        return "Returning Plate " + suffix;
    case nmk::PlateState::Dirty:
        return "Dirty Plate " + suffix;
    case nmk::PlateState::Washing:
        return "Washing Plate " + suffix;
    }
    return "Plate " + suffix;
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

bool HasFriedEggOnPlate(nmk::PlateId id, const nmk::PlateSystem& plates)
{
    return plates.isValidId(id) &&
           plates.state(id) == nmk::PlateState::Loaded &&
           plates.itemCount(id) == 1 &&
           plates.item(id, 0) == nmk::MakeTag(nmk::DishId::FriedEgg, nmk::CookState::Cooked);
}

std::string FormatTenths(float seconds)
{
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%.1f", seconds);
    return std::string(buf);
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
    // === [本步新增：阶段3收尾：接入C订单与统一计分] begin ===
    const bool ordersOk = nmk::RunOrderSelfCheck(); // 调用 C 的订单模块自检；返回 true 表示全部检查通过
    CCLOG("Stage 3 - orders: %s", ordersOk ? "PASS" : "FAIL"); // 把 bool 转成 PASS/FAIL 写入日志
    // === [本步新增：阶段3收尾：接入C订单与统一计分] end ===
    CCLOG("Stage 3 - food: %s, plates: %s, pickup: %s, cooking: %s",
          foodOk ? "PASS" : "FAIL",
          platesOk ? "PASS" : "FAIL",
          pickupOk ? "PASS" : "FAIL",
          cookingOk ? "PASS" : "FAIL");

    selfCheckSummary_ = "Checks | Food:" + std::string(foodOk ? "PASS" : "FAIL") +
                        " Plate:" + std::string(platesOk ? "PASS" : "FAIL") +
                        " Pickup:" + std::string(pickupOk ? "PASS" : "FAIL") +
                        " Cook:" + std::string(cookingOk ? "PASS" : "FAIL");
    // === [本步新增：阶段3收尾：接入C订单与统一计分] begin ===
    selfCheckSummary_ += " Order:" + std::string(ordersOk ? "PASS" : "FAIL"); // += 在已有自检文字末尾接上订单结果
    // === [本步新增：阶段3收尾：接入C订单与统一计分] end ===

    // 2. 初始化地图数据与 3D / 2D 视图层
    stations_ = nmk::BuildLevel1Stations();
    const auto visibleSize = cocos2d::Director::getInstance()->getVisibleSize();
    if (!buildWorldVisuals(visibleSize) || !buildHudVisuals(visibleSize))
    {
        return false;
    }

    // 3. 注册键盘监听（WASD 移动，E 单次防连发，F 长按洗盘，R 重开）
    auto* keyboard = cocos2d::EventListenerKeyboard::create();
    if (keyboard == nullptr)
    {
        return false;
    }

    keyboard->onKeyPressed = [this](cocos2d::EventKeyboard::KeyCode key, cocos2d::Event*)
    {
        setMoveKey(key, true);
        if (key == cocos2d::EventKeyboard::KeyCode::KEY_E && !interactKeyDown_)
        {
            interactKeyDown_ = true;
            handleInteract();
        }
        else if (key == cocos2d::EventKeyboard::KeyCode::KEY_F)
        {
            washKeyDown_ = true;
        }
        else if (key == cocos2d::EventKeyboard::KeyCode::KEY_R && !resetKeyDown_)
        {
            resetKeyDown_ = true;
            resetScene();
        }
    };

    keyboard->onKeyReleased = [this](cocos2d::EventKeyboard::KeyCode key, cocos2d::Event*)
    {
        setMoveKey(key, false);
        if (key == cocos2d::EventKeyboard::KeyCode::KEY_E)
        {
            interactKeyDown_ = false;
        }
        else if (key == cocos2d::EventKeyboard::KeyCode::KEY_F)
        {
            washKeyDown_ = false;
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

    // 夜市木台底座
    if (CreateShape(world_, false, {4.0f, -0.44f, 2.5f}, {9.4f, 0.48f, 6.4f},
                    cocos2d::Color3B(87, 62, 59)) == nullptr)
    {
        return false;
    }

    // 后排条纹雨棚与暖灯笼（沿用原型视觉，位置不遮挡后排锅与出餐口）
    for (int i = 0; i < 8; ++i)
    {
        CreateShape(world_, false, {i * 0.43f + 0.52f, 1.82f, -0.50f}, {0.44f, 0.12f, 0.65f},
                    (i % 2 != 0) ? cocos2d::Color3B(238, 201, 155)
                                 : cocos2d::Color3B(181, 68, 48));
    }
    for (float x : {0.31f, 3.74f, 7.80f})
    {
        CreateShape(world_, false, {x, 0.90f, -0.52f}, {0.10f, 1.80f, 0.10f},
                    cocos2d::Color3B(99, 67, 51));
        CreateShape(world_, true, {x, 1.50f, -0.22f}, {0.29f, 0.39f, 0.29f},
                    cocos2d::Color3B(245, 119, 47));
    }

    // 9×6 棋盘格地板
    for (int row = 0; row < nmk::kLevel1Rows; ++row)
    {
        for (int col = 0; col < nmk::kLevel1Cols; ++col)
        {
            CreateShape(world_, false, {static_cast<float>(col), -0.12f, static_cast<float>(row)},
                        {0.99f, 0.24f, 0.99f},
                        ((row + col) % 2 == 0) ? cocos2d::Color3B(211, 183, 143)
                                               : cocos2d::Color3B(231, 201, 161));
        }
    }

    // A2: 按第一关全工位摆齐 17 个工位与动态挂件
    rackPlateNodes_.clear();
    returnPlateNodes_.clear();
    for (const auto& cell : stations_)
    {
        buildStationDecor(cell);
    }

    // A1: 用 round.c3t 拼装圆润小动物厨师及手持挂件
    chef_ = cocos2d::Node::create();
    if (chef_ == nullptr)
    {
        return false;
    }
    world_->addChild(chef_);

    const cocos2d::Color3B fur(212, 151, 94);
    const cocos2d::Color3B dark(61, 42, 39);
    const cocos2d::Color3B apron(47, 111, 110);
    CreateShape(chef_, true, {0.0f, 0.38f, 0.0f}, {0.54f, 0.68f, 0.44f}, apron);
    CreateShape(chef_, true, {0.0f, 0.80f, 0.0f}, {0.62f, 0.55f, 0.53f}, fur);
    for (int sign : {-1, 1})
    {
        CreateShape(chef_, true, {sign * 0.23f, 1.03f, 0.0f}, {0.23f, 0.20f, 0.18f}, fur);
        CreateShape(chef_, true, {sign * 0.13f, 0.85f, 0.22f}, {0.065f, 0.075f, 0.065f}, dark);
        CreateShape(chef_, true, {sign * 0.16f, 0.10f, 0.04f}, {0.21f, 0.20f, 0.24f}, dark);
    }
    CreateShape(chef_, true, {0.0f, 0.74f, 0.23f}, {0.28f, 0.20f, 0.14f},
                cocos2d::Color3B(246, 216, 163));
    CreateShape(chef_, true, {0.0f, 0.78f, 0.30f}, {0.095f, 0.075f, 0.065f}, dark);

    // 厨师右前方的手持 3D 挂件（食物、盘子与盘上煎蛋）
    handFoodNode_ = CreateShape(chef_, true, {0.28f, 0.44f, 0.30f}, {0.25f, 0.22f, 0.25f},
                                cocos2d::Color3B(255, 244, 214));
    handPlateNode_ = CreateShape(chef_, true, {0.28f, 0.43f, 0.32f}, {0.42f, 0.08f, 0.42f},
                                 cocos2d::Color3B(240, 238, 216));
    handEggWhiteNode_ = CreateShape(chef_, true, {0.28f, 0.47f, 0.32f}, {0.28f, 0.05f, 0.26f},
                                    cocos2d::Color3B(250, 248, 238));
    handEggYolkNode_ = CreateShape(chef_, true, {0.28f, 0.50f, 0.32f}, {0.14f, 0.06f, 0.14f},
                                   cocos2d::Color3B(255, 195, 45));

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

    CreateShape(world_, false, {x, 0.28f, z}, {0.94f, 0.56f, 0.94f}, baseColor);
    CreateShape(world_, false, {x, 0.60f, z}, {0.94f, 0.09f, 0.94f},
                cocos2d::Color3B(231, 202, 155));

    switch (cell.kind)
    {
    case nmk::StationKind::EmptyTable:
    {
        TableVisualNodes nodes;
        nodes.food = CreateShape(world_, true, {x, 0.77f, z}, {0.30f, 0.24f, 0.28f},
                                 cocos2d::Color3B(255, 244, 214));
        nodes.plate = CreateShape(world_, true, {x, 0.69f, z}, {0.58f, 0.08f, 0.54f},
                                  cocos2d::Color3B(240, 238, 216));
        nodes.eggWhite = CreateShape(world_, true, {x, 0.74f, z}, {0.38f, 0.05f, 0.34f},
                                     cocos2d::Color3B(250, 248, 238));
        nodes.eggYolk = CreateShape(world_, true, {x, 0.78f, z}, {0.18f, 0.06f, 0.18f},
                                    cocos2d::Color3B(255, 195, 45));
        if (cell.subIndex >= 0 && cell.subIndex < static_cast<int>(tableVisuals_.size()))
        {
            tableVisuals_[cell.subIndex] = nodes;
        }
        break;
    }
    case nmk::StationKind::RiceBin:
    case nmk::StationKind::EggCrate:
    case nmk::StationKind::BeefBox:
    {
        const cocos2d::Color3B itemColor =
            (cell.kind == nmk::StationKind::BeefBox) ? cocos2d::Color3B(161, 63, 57)
            : (cell.kind == nmk::StationKind::EggCrate) ? cocos2d::Color3B(239, 178, 106)
                                                        : cocos2d::Color3B(255, 244, 214);
        for (int j = 0; j < 3; ++j)
        {
            CreateShape(world_, true,
                        {x + (j - 1) * 0.20f, 0.75f, z + (j % 2) * 0.10f},
                        {0.25f, 0.22f, 0.23f}, itemColor);
        }
        break;
    }
    case nmk::StationKind::CuttingBoard:
        CreateShape(world_, false, {x, 0.69f, z}, {0.67f, 0.08f, 0.50f},
                    cocos2d::Color3B(174, 115, 60));
        break;
    case nmk::StationKind::Wok:
    {
        CreateShape(world_, true, {x, 0.69f, z}, {0.72f, 0.18f, 0.68f},
                    cocos2d::Color3B(48, 57, 62));
        CreateShape(world_, false, {x + 0.34f, 0.72f, z + 0.18f}, {0.34f, 0.07f, 0.09f},
                    cocos2d::Color3B(74, 52, 45));
        if (cell.subIndex >= 0 && cell.subIndex < static_cast<int>(wokFoodNodes_.size()))
        {
            wokFoodNodes_[cell.subIndex] = CreateShape(
                world_, true, {x, 0.78f, z}, {0.38f, 0.14f, 0.34f},
                cocos2d::Color3B(255, 244, 214));
        }
        break;
    }
    case nmk::StationKind::ServingCounter:
        CreateShape(world_, false, {x, 1.22f, z - 0.24f}, {0.09f, 1.20f, 0.09f},
                    cocos2d::Color3B(95, 64, 43));
        CreateShape(world_, false, {x, 1.65f, z - 0.21f}, {0.85f, 0.44f, 0.11f},
                    cocos2d::Color3B(225, 85, 49));
        CreateShape(world_, false, {x, 0.67f, z}, {0.66f, 0.06f, 0.56f},
                    cocos2d::Color3B(236, 128, 72));
        break;
    case nmk::StationKind::PlatingStation:
        CreateShape(world_, false, {x, 0.66f, z}, {0.72f, 0.04f, 0.62f},
                    cocos2d::Color3B(218, 224, 200));
        platingPlateNode_ = CreateShape(world_, true, {x, 0.71f, z}, {0.58f, 0.08f, 0.54f},
                                        cocos2d::Color3B(240, 238, 216));
        platingEggWhiteNode_ = CreateShape(world_, true, {x, 0.76f, z}, {0.38f, 0.05f, 0.34f},
                                           cocos2d::Color3B(250, 248, 238));
        platingEggYolkNode_ = CreateShape(world_, true, {x, 0.80f, z}, {0.18f, 0.06f, 0.18f},
                                          cocos2d::Color3B(255, 195, 45));
        break;
    case nmk::StationKind::TrashBin:
        CreateShape(world_, true, {x, 0.70f, z}, {0.62f, 0.14f, 0.62f},
                    cocos2d::Color3B(44, 47, 52));
        CreateShape(world_, false, {x, 0.65f, z}, {0.58f, 0.04f, 0.58f},
                    cocos2d::Color3B(210, 92, 62));
        break;
    case nmk::StationKind::DirtyReturn:
        CreateShape(world_, false, {x, 0.66f, z}, {0.70f, 0.04f, 0.60f},
                    cocos2d::Color3B(162, 134, 96));
        for (std::uint32_t i = 0; i < plateSystem_.plateCount(); ++i)
        {
            returnPlateNodes_.push_back(CreateShape(
                world_, true, {x, 0.71f + static_cast<float>(i) * 0.07f, z},
                {0.56f, 0.07f, 0.52f}, cocos2d::Color3B(156, 134, 98)));
        }
        break;
    case nmk::StationKind::WashSink:
        CreateShape(world_, true, {x, 0.68f, z}, {0.74f, 0.09f, 0.62f},
                    cocos2d::Color3B(94, 174, 186));
        sinkPlateNode_ = CreateShape(world_, true, {x, 0.74f, z}, {0.54f, 0.08f, 0.50f},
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

bool GameScene::buildHudVisuals(const cocos2d::Size& visibleSize)
{
    topHudLabel_ = cocos2d::Label::createWithSystemFont("", "Arial", 14);
    if (topHudLabel_ == nullptr)
    {
        return false;
    }
    topHudLabel_->setAnchorPoint({0.0f, 1.0f});
    topHudLabel_->setPosition(14.0f, visibleSize.height - 8.0f);
    addChild(topHudLabel_, 3);

    progressDraw_ = cocos2d::DrawNode::create();
    if (progressDraw_ == nullptr)
    {
        return false;
    }
    addChild(progressDraw_, 3);

    const float panelRight = visibleSize.width - 16.0f;
    progressTitleLabel_ = cocos2d::Label::createWithSystemFont(
        "Wok & Sink Progress", "Arial", 14);
    if (progressTitleLabel_ == nullptr)
    {
        return false;
    }
    progressTitleLabel_->setAnchorPoint({1.0f, 1.0f});
    progressTitleLabel_->setPosition(panelRight, visibleSize.height - 10.0f);
    addChild(progressTitleLabel_, 3);

    for (int i = 0; i < 2; ++i)
    {
        wokBarLabels_[i] = cocos2d::Label::createWithSystemFont("", "Arial", 13);
        if (wokBarLabels_[i] == nullptr)
        {
            return false;
        }
        wokBarLabels_[i]->setAnchorPoint({1.0f, 1.0f});
        wokBarLabels_[i]->setPosition(panelRight, visibleSize.height - 34.0f - i * 42.0f);
        addChild(wokBarLabels_[i], 3);
    }

    sinkBarLabel_ = cocos2d::Label::createWithSystemFont("", "Arial", 13);
    if (sinkBarLabel_ == nullptr)
    {
        return false;
    }
    sinkBarLabel_->setAnchorPoint({1.0f, 1.0f});
    sinkBarLabel_->setPosition(panelRight, visibleSize.height - 118.0f);
    addChild(sinkBarLabel_, 3);

    bottomStatusLabel_ = cocos2d::Label::createWithSystemFont("", "Arial", 15);
    if (bottomStatusLabel_ == nullptr)
    {
        return false;
    }
    bottomStatusLabel_->setPosition(visibleSize.width * 0.5f, 42.0f);
    addChild(bottomStatusLabel_, 3);

    feedbackLabel_ = cocos2d::Label::createWithSystemFont("", "Arial", 15);
    if (feedbackLabel_ == nullptr)
    {
        return false;
    }
    feedbackLabel_->setColor(cocos2d::Color3B(255, 232, 130));
    feedbackLabel_->setPosition(visibleSize.width * 0.5f, 18.0f);
    addChild(feedbackLabel_, 3);

    return true;
}

void GameScene::resetScene()
{
    playerX_ = nmk::kLevel1SpawnX;
    playerZ_ = nmk::kLevel1SpawnZ;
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
    platingStation_.Clear();

    plateSystem_.reset();
    plateLocations_.assign(plateSystem_.plateCount(), PlateLocation::OnRack);
    returnQueue_.clear();

    // === [本步新增：阶段3收尾：接入C订单与统一计分] begin ===
    orderBook_.reset(); // C 清空旧订单和旧分数；重开时不沿用上一局结果
    orderBook_.addFriedEggOrder(); // 添加第 1 张煎蛋订单，分值由 C 的 ScoreRules 提供
    orderBook_.addFriedEggOrder(); // 再加第 2 张同菜订单，用来演示一次交单只消除一张
    servedCount_ = 0; // A 的交付次数也回到 0；锅、盘、手持数据沿用本函数原来的重置
    // === [本步新增：阶段3收尾：接入C订单与统一计分] end ===
    feedbackText_ = "Stage 3: Take Egg -> Wok -> Plate -> Serve -> Wash (hold F). Press R to reset.";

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
    // 1. 使用同一份帧间隔 dt 推进移动与 B/C 状态机，防止切窗瞬间大跳跃
    const float stepDt = std::min(dt, 0.05f);

    const float dx = (moveRight_ ? 1.0f : 0.0f) - (moveLeft_ ? 1.0f : 0.0f);
    const float dz = (moveDown_ ? 1.0f : 0.0f) - (moveUp_ ? 1.0f : 0.0f);
    const float len = std::sqrt(dx * dx + dz * dz);
    if (len > 0.0f)
    {
        faceX_ = dx / len;
        faceZ_ = dz / len;
        const float step = kPlayerSpeed * stepDt;
        if (nmk::CanStandAt(playerX_ + faceX_ * step, playerZ_))
        {
            playerX_ += faceX_ * step;
        }
        if (nmk::CanStandAt(playerX_, playerZ_ + faceZ_ * step))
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

    // 2. 更新选中工位并判断此刻是否正面向水槽长按 F 洗盘
    const int nextTarget = nmk::FindTargetStation(
        stations_, playerX_, playerZ_, faceX_, faceZ_);
    bool needRefreshVisuals = (nextTarget != selectedStationIndex_);
    selectedStationIndex_ = nextTarget;

    const bool facingSink =
        selectedStationIndex_ >= 0 &&
        selectedStationIndex_ < static_cast<int>(stations_.size()) &&
        stations_[selectedStationIndex_].kind == nmk::StationKind::WashSink;
    const bool washHeld =
        washKeyDown_ && facingSink && (plateSystem_.sinkPlate() != nmk::kInvalidPlateId);

    // 3. 记录两口锅更新前熟度，用同一份 stepDt 推进 B（双锅）和 C（回收与洗盘）
    std::array<nmk::CookState, 2> beforeCook{nmk::CookState::Raw, nmk::CookState::Raw};
    std::array<bool, 2> hadFood{!woks_[0].IsEmpty(), !woks_[1].IsEmpty()};
    for (int i = 0; i < 2; ++i)
    {
        if (const nmk::Item* p = woks_[i].Peek())
        {
            beforeCook[i] = p->parts[0].cook;
        }
        woks_[i].Update(stepDt);
    }

    plateSystem_.update(stepDt, washHeld);
    const std::size_t prevReturnCount = returnQueue_.size();
    syncReturnedPlates();
    if (returnQueue_.size() != prevReturnCount)
    {
        needRefreshVisuals = true;
    }

    for (int i = 0; i < 2; ++i)
    {
        if (hadFood[i])
        {
            if (const nmk::Item* p = woks_[i].Peek())
            {
                if (p->parts[0].cook != beforeCook[i])
                {
                    needRefreshVisuals = true;
                    if (p->parts[0].cook == nmk::CookState::Cooked)
                    {
                        feedbackText_ = "Wok " + std::to_string(i + 1) +
                                        ": Fried Egg is COOKED! Take it before it burns.";
                    }
                    else if (p->parts[0].cook == nmk::CookState::Burnt)
                    {
                        feedbackText_ = "Wok " + std::to_string(i + 1) +
                                        ": Egg BURNT! Take out and discard in Trash Bin.";
                    }
                }
            }
        }
    }

    // 检查是否正在等待洗盘满 3 秒以同步水槽白盘颜色
    const nmk::PlateId sinkId = plateSystem_.sinkPlate();
    if (washHeld && sinkId != nmk::kInvalidPlateId &&
        plateSystem_.washProgress(sinkId) >= plateSystem_.washDuration())
    {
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
            feedbackText_ = "Dirty Plate #" + std::to_string(pid) +
                            " returned! Take to Sink and hold F to wash.";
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
        feedbackText_ = "No station targeted. Move closer and face a counter.";
        refreshVisuals();
        return;
    }

    const nmk::StationCell& target = stations_[selectedStationIndex_];
    switch (target.kind)
    {
    case nmk::StationKind::EggCrate:
        interactWithEggCrate();
        break;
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
    case nmk::StationKind::RiceBin:
    case nmk::StationKind::BeefBox:
    case nmk::StationKind::CuttingBoard:
        feedbackText_ = std::string(target.label) +
                        " opens in Stage 4 (Stage 3 focuses on Fried Egg loop).";
        break;
    }

    refreshVisuals();
    refreshProgressBars();
}

void GameScene::interactWithEggCrate()
{
    if (handKind_ == HandKind::Plate)
    {
        feedbackText_ = "Refused: Hand holds " + DescribePlate(heldPlateId_, plateSystem_) +
                        ", cannot take Egg.";
        return;
    }
    const nmk::FoodResult result = eggCrate_.Take(heldFood_);
    if (result == nmk::FoodResult::Ok)
    {
        handKind_ = HandKind::Food;
        feedbackText_ = "Took 1 Raw Egg from Egg Crate.";
    }
    else
    {
        feedbackText_ = "Refused: Hand already holds food (" +
                        std::string(nmk::ToString(result)) + ").";
    }
}

void GameScene::interactWithWok(int wokIndex)
{
    if (wokIndex < 0 || wokIndex >= static_cast<int>(woks_.size()))
    {
        return;
    }
    nmk::WokStation& wok = woks_[wokIndex];
    const std::string wokName = "Wok " + std::to_string(wokIndex + 1);

    if (handKind_ == HandKind::Plate)
    {
        feedbackText_ = "Refused: Plates go to Plating Station, not " + wokName + ".";
        return;
    }

    if (handKind_ == HandKind::Food)
    {
        const nmk::FoodResult result = wok.Put(heldFood_);
        if (result == nmk::FoodResult::Ok)
        {
            heldFood_ = nmk::Item{};
            handKind_ = HandKind::None;
            feedbackText_ = "Put Egg into " + wokName + " — cooking started.";
        }
        else
        {
            feedbackText_ = "Refused by " + wokName + ": " +
                            std::string(nmk::ToString(result)) +
                            " (hand item preserved).";
        }
        return;
    }

    // 空手可随时从锅取出食材（未熟保持已加热进度，熟蛋可装盘，焦蛋可去扔垃圾桶）
    const nmk::FoodResult result = wok.Take(heldFood_);
    if (result == nmk::FoodResult::Ok)
    {
        handKind_ = HandKind::Food;
        feedbackText_ = "Took " + DescribeFoodItem(heldFood_) + " from " + wokName + ".";
    }
    else
    {
        feedbackText_ = wokName + " is empty (" + std::string(nmk::ToString(result)) + ").";
    }
}

void GameScene::interactWithPlateRack()
{
    if (handKind_ == HandKind::Food)
    {
        feedbackText_ = "Refused: Hand holds " + DescribeFoodItem(heldFood_) +
                        ", cannot take Plate (put on Table or Trash).";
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
            feedbackText_ = "Returned Clean Plate #" + std::to_string(returnedId) +
                            " back to Rack.";
        }
        else
        {
            feedbackText_ = "Refused: Only empty Clean Plate can return to Rack (" +
                            DescribePlate(heldPlateId_, plateSystem_) + " kept).";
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
        feedbackText_ = "Picked up Clean Plate #" + std::to_string(pickedId) + " from Rack.";
    }
    else
    {
        feedbackText_ = "Refused: No clean plate left on Rack (" +
                        std::string(nmk::ToString(result)) + ").";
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
            feedbackText_ = "Placed Clean Plate #" + std::to_string(placedId) +
                            " on Plating Station.";
        }
        else
        {
            feedbackText_ = "Refused at Plating Station: " +
                            std::string(nmk::ToString(result)) + " (plate kept).";
        }
        return;
    }

    if (handKind_ == HandKind::Food)
    {
        const nmk::PlatingResult result = platingStation_.PlateFood(heldFood_, plateSystem_);
        if (result == nmk::PlatingResult::Ok)
        {
            handKind_ = HandKind::None;
            feedbackText_ = "Plated Fried Egg onto Plate #" +
                            std::to_string(platingStation_.PlateOnStation()) + "!";
        }
        else
        {
            feedbackText_ = "Refused plating: " + std::string(nmk::ToString(result)) +
                            " (" + DescribeFoodItem(heldFood_) + " preserved).";
        }
        return;
    }

    nmk::PlateId takenId = nmk::kInvalidPlateId;
    const nmk::PlatingResult result = platingStation_.TakePlate(takenId);
    if (result == nmk::PlatingResult::Ok)
    {
        heldPlateId_ = takenId;
        plateLocations_[takenId] = PlateLocation::InHand;
        handKind_ = HandKind::Plate;
        feedbackText_ = "Took " + DescribePlate(takenId, plateSystem_) +
                        " from Plating Station.";
    }
    else
    {
        feedbackText_ = "Plating Station is empty (" + std::string(nmk::ToString(result)) + ").";
    }
}

void GameScene::interactWithServingCounter()
{
    // === [本步新增：阶段3收尾：接入C订单与统一计分] begin ===
    // 运行顺序：按 E → handleInteract 确认是出餐口 → 本函数 → C 核对并消单 → A 更新盘位置 → 入口刷新画面。
    if (handKind_ != HandKind::Plate || heldPlateId_ == nmk::kInvalidPlateId) // A 先保证传给 C 的是玩家手持的盘号
    {
        feedbackText_ = (handKind_ == HandKind::Food) // 条件表达式：手持食物时提示先装盘，否则提示拿成品盘
                            ? "Refused serve: Plate the Cooked Egg at Plating Station first."
                            : "Refused serve: Carry a Fried Egg Plate to serve.";
        return; // 手里没有盘子，本次结束，不调用 C、不改变任何物品或订单
    }

    const nmk::OrderResult result = orderBook_.tryServe(heldPlateId_, plateSystem_); // 【A→C】传盘号与餐盘系统引用；C 核对整盘，成功才消一单、加分并启动原盘回收
    if (result == nmk::OrderResult::Ok) // 只有 C 返回成功，A 才能清手和转移盘子的物理位置
    {
        const nmk::PlateId servedId = heldPlateId_; // 先保存原盘号；下面清手后仍需用它更新位置和提示
        plateLocations_[servedId] = PlateLocation::AwaitingReturn; // A 记录该盘在等待回收；C 已负责盘状态和回收计时
        heldPlateId_ = nmk::kInvalidPlateId; // 清除玩家手中的盘号，避免原盘同时出现在手中和回收流程
        handKind_ = HandKind::None; // 手持类别同步改为空手
        ++servedCount_; // 成功交付次数加 1；分数由 C 管理，这里不再写 score_ += 100
        feedbackText_ = "Served Fried Egg on Plate #" + std::to_string(servedId) + // std::to_string 把数字变成可显示的文字
                        "! Score: " + std::to_string(orderBook_.score()) + // 读取 C 的真实总分，煎蛋目前每份 1 分
                        " | Orders left: " + std::to_string(orderBook_.orderCount()) + // 读取未完成订单数，不在 A 另存一份
                        " (Plate returns dirty in 3s).";
    }
    else // NoOrder、空盘、错菜、生/焦菜等失败原因，都由 C 的结果枚举给出
    {
        feedbackText_ = "Refused serve: " + std::string(nmk::ToString(result)) + // 团队 ToString 将结果枚举转成提示文字
                        " (plate, orders and score kept)."; // 失败时不清手、不移盘、不增加交付数；C 保证订单/盘/分不变
    }
    // === [本步新增：阶段3收尾：接入C订单与统一计分] end ===
}

void GameScene::interactWithDirtyReturn()
{
    if (handKind_ != HandKind::None)
    {
        feedbackText_ = "Refused: Hands full, cannot pick dirty plate from Return.";
        return;
    }
    if (returnQueue_.empty())
    {
        feedbackText_ = "Dirty Return is empty.";
        return;
    }

    const nmk::PlateId dirtyId = returnQueue_.front();
    returnQueue_.pop_front();
    plateLocations_[dirtyId] = PlateLocation::InHand;
    heldPlateId_ = dirtyId;
    handKind_ = HandKind::Plate;
    feedbackText_ = "Picked up Dirty Plate #" + std::to_string(dirtyId) +
                    " from Return. Place in Wash Sink!";
}

void GameScene::interactWithWashSink()
{
    if (handKind_ == HandKind::Food)
    {
        feedbackText_ = "Refused: Wash Sink accepts Dirty Plates only, not food.";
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
            feedbackText_ = "Put Dirty Plate #" + std::to_string(sinkId) +
                            " in Sink. Hold F here to wash!";
        }
        else
        {
            feedbackText_ = "Refused at Sink: " + std::string(nmk::ToString(result)) +
                            " (" + DescribePlate(heldPlateId_, plateSystem_) + " kept).";
        }
        return;
    }

    const nmk::PlateId sinkId = plateSystem_.sinkPlate();
    if (sinkId == nmk::kInvalidPlateId)
    {
        feedbackText_ = "Wash Sink is empty. Bring a Dirty Plate here.";
        return;
    }

    const nmk::PlateResult result = plateSystem_.tryFinishWash(sinkId);
    if (result == nmk::PlateResult::Ok)
    {
        plateLocations_[sinkId] = PlateLocation::InHand;
        heldPlateId_ = sinkId;
        handKind_ = HandKind::Plate;
        feedbackText_ = "Took Clean Plate #" + std::to_string(sinkId) +
                        " from Sink! Ready to reuse or return to Rack.";
    }
    else if (result == nmk::PlateResult::WashNotFinished)
    {
        feedbackText_ = "Washing Plate #" + std::to_string(sinkId) + ": " +
                        FormatTenths(plateSystem_.washProgress(sinkId)) + " / " +
                        FormatTenths(plateSystem_.washDuration()) + "s — hold F!";
    }
    else
    {
        feedbackText_ = "Refused at Sink: " + std::string(nmk::ToString(result)) + ".";
    }
}

void GameScene::interactWithTrashBin()
{
    if (handKind_ == HandKind::Plate)
    {
        feedbackText_ = "Refused: Do not trash " + DescribePlate(heldPlateId_, plateSystem_) +
                        "! Return clean plate to Rack.";
        return;
    }
    if (handKind_ == HandKind::None)
    {
        feedbackText_ = "Trash Bin: Hand is empty.";
        return;
    }

    const std::string discardedName = DescribeFoodItem(heldFood_);
    const nmk::FoodResult result = trashBin_.Discard(heldFood_);
    if (result == nmk::FoodResult::Ok)
    {
        handKind_ = HandKind::None;
        feedbackText_ = "Discarded " + discardedName + " into Trash Bin.";
    }
    else
    {
        feedbackText_ = "Trash Bin failed: " + std::string(nmk::ToString(result)) + ".";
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
    const std::string tableName = "Table " + std::to_string(tableIndex + 1);

    if (handKind_ == HandKind::Food)
    {
        if (tablePlateId != nmk::kInvalidPlateId)
        {
            feedbackText_ = "Refused: " + tableName + " already has " +
                            DescribePlate(tablePlateId, plateSystem_) + ".";
            return;
        }
        const std::string foodName = DescribeFoodItem(heldFood_);
        const nmk::FoodResult result = table.Put(heldFood_);
        if (result == nmk::FoodResult::Ok)
        {
            heldFood_ = nmk::Item{};
            handKind_ = HandKind::None;
            feedbackText_ = "Put " + foodName + " on " + tableName + ".";
        }
        else
        {
            feedbackText_ = "Refused: " + tableName + " already holds food (" +
                            std::string(nmk::ToString(result)) + ").";
        }
        return;
    }

    if (handKind_ == HandKind::Plate)
    {
        if (!table.IsEmpty())
        {
            feedbackText_ = "Refused: " + tableName + " already has food, cannot place Plate #" +
                            std::to_string(heldPlateId_) + ".";
            return;
        }
        if (tablePlateId != nmk::kInvalidPlateId)
        {
            feedbackText_ = "Refused: " + tableName + " already has Plate #" +
                            std::to_string(tablePlateId) + ".";
            return;
        }

        const nmk::PlateId placedId = heldPlateId_;
        tablePlateId = placedId;
        plateLocations_[placedId] = PlateLocation::OnTable;
        heldPlateId_ = nmk::kInvalidPlateId;
        handKind_ = HandKind::None;
        feedbackText_ = "Put " + DescribePlate(placedId, plateSystem_) + " on " + tableName + ".";
        return;
    }

    if (!table.IsEmpty())
    {
        const nmk::FoodResult result = table.Take(heldFood_);
        if (result == nmk::FoodResult::Ok)
        {
            handKind_ = HandKind::Food;
            feedbackText_ = "Took " + DescribeFoodItem(heldFood_) + " from " + tableName + ".";
        }
        else
        {
            feedbackText_ = "Refused take from " + tableName + ": " +
                            std::string(nmk::ToString(result)) + ".";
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
        feedbackText_ = "Took " + DescribePlate(takenId, plateSystem_) + " from " + tableName + ".";
        return;
    }

    feedbackText_ = tableName + " is empty.";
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
    const bool showHandEgg = showHandPlate && HasFriedEggOnPlate(heldPlateId_, plateSystem_);
    if (handFoodNode_ != nullptr)
    {
        handFoodNode_->setVisible(showHandFood);
        if (showHandFood)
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
        const bool hasEgg = hasPlate && HasFriedEggOnPlate(pid, plateSystem_);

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
    const bool hasPlatingEgg = hasPlatingPlate && HasFriedEggOnPlate(platingId, plateSystem_);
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

    // 7. 左上角与底部 HUD 文本
    if (topHudLabel_ != nullptr)
    {
        std::string topText = "NIGHT MARKET KITCHEN - Stage 3 (Level 1: Fried Egg)\n";
        topText += selfCheckSummary_ + "\n";
        // === [本步新增：阶段3收尾：接入C订单与统一计分] begin ===
        topText += "Orders: " + std::to_string(orderBook_.orderCount()) + // HUD 直接查询 C，交一份后应显示 2→1→0
                   " Fried Egg | Served: " + std::to_string(servedCount_) + // A 只提供已经成功交付的次数
                   " | Score: " + std::to_string(orderBook_.score()) + "\n"; // 分数同样从 C 读取，避免界面与订单各算各的

        // === [本步新增：阶段3收尾：接入C订单与统一计分] end ===
        topText += "Plates (" + std::string(conserved ? "4/4 OK" : "ERR") + "): Rack=" +
                   std::to_string(rack) + " Hand=" + std::to_string(hand) +
                   " Table=" + std::to_string(table) + " Plat=" + std::to_string(plating) +
                   " Wait=" + std::to_string(awaiting) + " Ret=" + std::to_string(ret) +
                   " Sink=" + std::to_string(sink) + "\n";
        topText += "Controls: WASD Move | E Use/Return | Hold F at Sink | R Reset";
        topHudLabel_->setString(topText);
    }

    if (bottomStatusLabel_ != nullptr)
    {
        std::string handStr = "Hand: Empty";
        if (handKind_ == HandKind::Food)
        {
            handStr = "Hand: " + DescribeFoodItem(heldFood_);
        }
        else if (handKind_ == HandKind::Plate)
        {
            handStr = "Hand: " + DescribePlate(heldPlateId_, plateSystem_);
        }

        std::string targetStr = "Facing: None";
        if (hasTarget)
        {
            const nmk::StationCell& target = stations_[selectedStationIndex_];
            targetStr = "Facing: " + std::string(target.label);
            if (target.kind == nmk::StationKind::EmptyTable)
            {
                targetStr += " #" + std::to_string(target.subIndex + 1);
                if (!emptyTables_[target.subIndex].IsEmpty())
                {
                    targetStr += " [" + DescribeFoodItem(*emptyTables_[target.subIndex].Peek()) + "]";
                }
                else if (tablePlateIds_[target.subIndex] != nmk::kInvalidPlateId)
                {
                    targetStr += " [" + DescribePlate(tablePlateIds_[target.subIndex], plateSystem_) + "]";
                }
                else
                {
                    targetStr += " [Empty]";
                }
            }
            else if (target.kind == nmk::StationKind::Wok)
            {
                targetStr += " #" + std::to_string(target.subIndex + 1);
                const nmk::Item* p = woks_[target.subIndex].Peek();
                targetStr += (p != nullptr) ? (" [" + DescribeFoodItem(*p) + "]") : " [Empty]";
            }
            else if (target.kind == nmk::StationKind::PlatingStation)
            {
                targetStr += platingStation_.HasPlate()
                                 ? (" [" + DescribePlate(platingStation_.PlateOnStation(), plateSystem_) + "]")
                                 : " [Empty]";
            }
            else if (target.kind == nmk::StationKind::DirtyReturn)
            {
                targetStr += returnQueue_.empty()
                                 ? " [Empty]"
                                 : (" [Next: #" + std::to_string(returnQueue_.front()) + "]");
            }
            else if (target.kind == nmk::StationKind::WashSink)
            {
                targetStr += (sinkId != nmk::kInvalidPlateId)
                                 ? (" [#" + std::to_string(sinkId) + " - Hold F]")
                                 : " [Empty]";
            }
            else if (target.kind == nmk::StationKind::PlateRack)
            {
                targetStr += " [" + std::to_string(rack) + " clean]";
            }
        }
        bottomStatusLabel_->setString(handStr + "   |   " + targetStr);
    }

    if (feedbackLabel_ != nullptr)
    {
        feedbackLabel_->setString(feedbackText_);
    }
}

void GameScene::refreshProgressBars()
{
    if (progressDraw_ == nullptr)
    {
        return;
    }
    progressDraw_->clear();

    const auto visibleSize = cocos2d::Director::getInstance()->getVisibleSize();
    const float barRight = visibleSize.width - 16.0f;
    const float barWidth = 170.0f;
    const float barHeight = 10.0f;
    const float barLeft = barRight - barWidth;
    const nmk::IngredientRule eggRule = nmk::RuleOf(nmk::IngredientId::Egg);

    auto drawBar = [this, barLeft, barWidth, barHeight](
                       float bottomY, float ratio, const cocos2d::Color4F& fillColor)
    {
        const float clamped = std::max(0.0f, std::min(1.0f, ratio));
        progressDraw_->drawSolidRect(
            {barLeft, bottomY}, {barLeft + barWidth, bottomY + barHeight},
            cocos2d::Color4F(0.14f, 0.16f, 0.20f, 0.90f));
        if (clamped > 0.0f)
        {
            progressDraw_->drawSolidRect(
                {barLeft, bottomY}, {barLeft + barWidth * clamped, bottomY + barHeight},
                fillColor);
        }
        progressDraw_->drawRect(
            {barLeft, bottomY}, {barLeft + barWidth, bottomY + barHeight},
            cocos2d::Color4F(0.70f, 0.72f, 0.76f, 0.90f));
    };

    // 2 口炒锅进度条
    for (int i = 0; i < 2; ++i)
    {
        const float topY = visibleSize.height - 34.0f - i * 42.0f;
        const float barBottom = topY - 28.0f;
        const nmk::Item* item = woks_[i].Peek();
        float ratio = 0.0f;
        cocos2d::Color4F color(0.45f, 0.45f, 0.48f, 1.0f);
        std::string label = "Wok " + std::to_string(i + 1) + ": Empty";

        if (item != nullptr && item->count >= 1)
        {
            const nmk::FoodPiece& p = item->parts[0];
            if (p.cook == nmk::CookState::Raw)
            {
                ratio = woks_[i].CookProgress();
                color = cocos2d::Color4F(0.95f, 0.78f, 0.22f, 1.0f);
                label = "Wok " + std::to_string(i + 1) + ": Cooking " +
                        std::to_string(static_cast<int>(ratio * 100.0f)) + "%";
            }
            else if (p.cook == nmk::CookState::Cooked)
            {
                const float burnSpan = std::max(0.1f, eggRule.burnSeconds - eggRule.cookSeconds);
                const float burnRemain = std::max(0.0f, eggRule.burnSeconds - p.heatSeconds);
                ratio = std::max(0.0f, std::min(1.0f, burnRemain / burnSpan));
                color = cocos2d::Color4F(0.24f, 0.84f, 0.36f, 1.0f);
                label = "Wok " + std::to_string(i + 1) + ": COOKED! (burn " +
                        FormatTenths(burnRemain) + "s)";
            }
            else
            {
                ratio = 1.0f;
                color = cocos2d::Color4F(0.86f, 0.20f, 0.18f, 1.0f);
                label = "Wok " + std::to_string(i + 1) + ": BURNT! Discard";
            }
        }
        if (wokBarLabels_[i] != nullptr)
        {
            wokBarLabels_[i]->setString(label);
        }
        drawBar(barBottom, ratio, color);
    }

    // 洗盘水槽进度条
    {
        const float topY = visibleSize.height - 118.0f;
        const float barBottom = topY - 28.0f;
        const nmk::PlateId sinkId = plateSystem_.sinkPlate();
        float ratio = 0.0f;
        cocos2d::Color4F color(0.45f, 0.45f, 0.48f, 1.0f);
        std::string label = "Sink: Empty";

        if (sinkId != nmk::kInvalidPlateId)
        {
            const float washed = plateSystem_.washProgress(sinkId);
            const float duration = plateSystem_.washDuration();
            ratio = (duration > 0.0f) ? (washed / duration) : 1.0f;
            const bool done = washed >= duration;
            color = done ? cocos2d::Color4F(0.24f, 0.84f, 0.36f, 1.0f)
                         : cocos2d::Color4F(0.26f, 0.72f, 0.94f, 1.0f);
            label = done ? ("Sink #" + std::to_string(sinkId) + ": CLEAN! Press E")
                         : ("Sink #" + std::to_string(sinkId) + ": " +
                            FormatTenths(washed) + "/" + FormatTenths(duration) + "s (Hold F)");
        }
        if (sinkBarLabel_ != nullptr)
        {
            sinkBarLabel_->setString(label);
        }
        drawBar(barBottom, ratio, color);
    }
}
