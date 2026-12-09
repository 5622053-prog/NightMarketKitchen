#include "World/GameScene.h"
#include "Gameplay/FoodSelfCheck.h"
#include "Gameplay/FoodTypes.h"
#include "Plates/PlateSelfCheck.h"
#include "Plates/PlateSystem.h"
#include <string>

bool GameScene::init()
{
    if (!cocos2d::Scene::init())
    {
        return false;
    }

    const bool foodOk = nmk::RunFoodSelfCheck();
    const bool platesOk = nmk::RunPlateSelfCheck();
    CCLOG("Stage 1 - food: %s, plates: %s",
          foodOk ? "PASS" : "FAIL", platesOk ? "PASS" : "FAIL");

    std::string text = "Night Market - A";
    text += foodOk ? "\nFood self-check: PASS" : "\nFood self-check: FAIL";
    text += platesOk ? "\nPlate self-check: PASS" : "\nPlate self-check: FAIL";

    // === [本步修改：配合 960x640 窗口放大字号、地面、墙桌与玩家出生点] begin ===
    auto title = cocos2d::Label::createWithSystemFont(
        text, "Arial", 18);
    if (title == nullptr)
    {
        return false;
    }

    const auto size = cocos2d::Director::getInstance()->getVisibleSize();
    const auto origin = cocos2d::Director::getInstance()->getVisibleOrigin();
    title->setPosition(origin.x + size.width / 2,
                       origin.y + size.height - 44.0f);
    addChild(title, 2);

    floorRect_ = cocos2d::Rect(origin.x + 60.0f,
                               origin.y + 36.0f,
                               size.width - 120.0f,
                               size.height - 120.0f);

    auto sceneMap = cocos2d::DrawNode::create();
    if (sceneMap == nullptr)
    {
        return false;
    }

    const cocos2d::Vec2 floorMin(floorRect_.getMinX(), floorRect_.getMinY());
    const cocos2d::Vec2 floorMax(floorRect_.getMaxX(), floorRect_.getMaxY());
    sceneMap->drawSolidRect(floorMin, floorMax,
                            cocos2d::Color4F(0.18f, 0.17f, 0.16f, 1.0f));
    sceneMap->drawRect(floorMin, floorMax,
                       cocos2d::Color4F(0.48f, 0.44f, 0.38f, 1.0f));

    obstacles_.clear();
    const cocos2d::Rect wallRect(origin.x + 180.0f, origin.y + 360.0f, 240.0f, 40.0f);
    const cocos2d::Rect tableRect(origin.x + 580.0f, origin.y + 240.0f, 90.0f, 90.0f);
    obstacles_.push_back(wallRect);
    obstacles_.push_back(tableRect);

    sceneMap->drawSolidRect(
        cocos2d::Vec2(wallRect.getMinX(), wallRect.getMinY()),
        cocos2d::Vec2(wallRect.getMaxX(), wallRect.getMaxY()),
        cocos2d::Color4F(0.42f, 0.42f, 0.46f, 1.0f));
    sceneMap->drawRect(
        cocos2d::Vec2(wallRect.getMinX(), wallRect.getMinY()),
        cocos2d::Vec2(wallRect.getMaxX(), wallRect.getMaxY()),
        cocos2d::Color4F(0.65f, 0.65f, 0.70f, 1.0f));

    sceneMap->drawSolidRect(
        cocos2d::Vec2(tableRect.getMinX(), tableRect.getMinY()),
        cocos2d::Vec2(tableRect.getMaxX(), tableRect.getMaxY()),
        cocos2d::Color4F(0.72f, 0.49f, 0.26f, 1.0f));
    sceneMap->drawRect(
        cocos2d::Vec2(tableRect.getMinX(), tableRect.getMinY()),
        cocos2d::Vec2(tableRect.getMaxX(), tableRect.getMaxY()),
        cocos2d::Color4F(0.90f, 0.72f, 0.48f, 1.0f));

    addChild(sceneMap, 0);

    auto wallLabel = cocos2d::Label::createWithSystemFont("Wall", "Arial", 16);
    if (wallLabel != nullptr)
    {
        wallLabel->setPosition(wallRect.getMidX(), wallRect.getMidY());
        addChild(wallLabel, 1);
    }

    auto tableLabel = cocos2d::Label::createWithSystemFont("Table", "Arial", 16);
    if (tableLabel != nullptr)
    {
        tableLabel->setPosition(tableRect.getMidX(), tableRect.getMidY());
        addChild(tableLabel, 1);
    }

    player_ = cocos2d::DrawNode::create();
    if (player_ == nullptr)
    {
        return false;
    }

    player_->drawSolidRect(
        cocos2d::Vec2(-kPlayerHalfSize, -kPlayerHalfSize),
        cocos2d::Vec2(kPlayerHalfSize, kPlayerHalfSize),
        cocos2d::Color4F::GREEN);
    player_->setPosition(origin.x + size.width / 2,
                         origin.y + 130.0f);
    addChild(player_, 1);
    // === [本步修改：配合 960x640 窗口放大字号、地面、墙桌与玩家出生点] end ===

    auto keyboard = cocos2d::EventListenerKeyboard::create();
    if (keyboard == nullptr)
    {
        return false;
    }

    keyboard->onKeyPressed = [this](cocos2d::EventKeyboard::KeyCode key, cocos2d::Event*)
    {
        setMoveKey(key, true);
    };

    keyboard->onKeyReleased = [this](cocos2d::EventKeyboard::KeyCode key, cocos2d::Event*)
    {
        setMoveKey(key, false);
    };

    getEventDispatcher()->addEventListenerWithSceneGraphPriority(keyboard, this);
    scheduleUpdate();
    return true;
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

bool GameScene::canMoveTo(float centerX, float centerY) const
{
    const cocos2d::Rect playerBox(
        centerX - kPlayerHalfSize,
        centerY - kPlayerHalfSize,
        kPlayerHalfSize * 2.0f,
        kPlayerHalfSize * 2.0f);

    if (playerBox.getMinX() < floorRect_.getMinX() ||
        playerBox.getMaxX() > floorRect_.getMaxX() ||
        playerBox.getMinY() < floorRect_.getMinY() ||
        playerBox.getMaxY() > floorRect_.getMaxY())
    {
        return false;
    }

    for (const auto &obstacle : obstacles_)
    {
        if (playerBox.intersectsRect(obstacle))
        {
            return false;
        }
    }

    return true;
}

void GameScene::update(float dt)
{
    const float x = (moveRight_ ? 1.0f : 0.0f)
                  - (moveLeft_  ? 1.0f : 0.0f);
    const float y = (moveUp_    ? 1.0f : 0.0f)
                  - (moveDown_  ? 1.0f : 0.0f);

    if (x == 0.0f && y == 0.0f)
    {
        return;
    }

    // === [本步修改：配合 960x640 窗口同步提高移动速度] begin ===
    const float speed = 220.0f;
    // === [本步修改：配合 960x640 窗口同步提高移动速度] end ===

    const float nextX = player_->getPositionX() + x * speed * dt;
    if (canMoveTo(nextX, player_->getPositionY()))
    {
        player_->setPositionX(nextX);
    }

    const float nextY = player_->getPositionY() + y * speed * dt;
    if (canMoveTo(player_->getPositionX(), nextY))
    {
        player_->setPositionY(nextY);
    }
}
