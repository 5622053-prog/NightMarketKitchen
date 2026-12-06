#include "World/GameScene.h"

bool GameScene::init()
{
    if (!cocos2d::Scene::init())
    {
        return false;
    }

    auto title = cocos2d::Label::createWithSystemFont(
        "Night Market - A", "Arial", 28);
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
