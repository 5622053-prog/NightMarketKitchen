#pragma once

#include "cocos2d.h"
#include <vector>

class GameScene : public cocos2d::Scene
{
public:
    CREATE_FUNC(GameScene);

    bool init() override;
    void update(float dt) override;

private:
    void setMoveKey(cocos2d::EventKeyboard::KeyCode key, bool isPressed);
    bool canMoveTo(float centerX, float centerY) const;

    // === [本步修改：配合 960x640 大窗口调整角色半边长] begin ===
    static constexpr float kPlayerHalfSize = 18.0f;
    // === [本步修改：配合 960x640 大窗口调整角色半边长] end ===

    cocos2d::DrawNode *player_ = nullptr;
    cocos2d::Rect floorRect_;
    std::vector<cocos2d::Rect> obstacles_;

    bool moveRight_ = false;
    bool moveLeft_ = false;
    bool moveUp_ = false;
    bool moveDown_ = false;
};
