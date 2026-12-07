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

    auto title = cocos2d::Label::createWithSystemFont(
        text, "Arial", 18);
    if (title == nullptr)
    {
        return false;
    }

    const auto size = cocos2d::Director::getInstance()->getVisibleSize();
    const auto origin = cocos2d::Director::getInstance()->getVisibleOrigin();
    title->setPosition(origin.x + size.width / 2,
                       origin.y + size.height / 2);
    addChild(title);

    return true;
}
