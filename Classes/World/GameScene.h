#pragma once

#include "cocos2d.h"
#include <vector>
#include "Gameplay/EggCrate.h"
#include "Gameplay/EmptyTable.h"
#include "Plates/PlateSystem.h"

class GameScene : public cocos2d::Scene
{
public:
    CREATE_FUNC(GameScene);

    bool init() override;
    void update(float dt) override;

private:
    void setMoveKey(cocos2d::EventKeyboard::KeyCode key, bool isPressed);
    bool canMoveTo(float centerX, float centerY) const;

    enum class StationKind
    {
        EggCrate = 0,
        PlateRack,
        EmptyTable
    };

    struct Station
    {
        StationKind kind = StationKind::EmptyTable;
        cocos2d::Rect rect;
        int tableIndex = -1;
        const char *label = "";
    };

    enum class HandKind
    {
        None = 0,
        Food,
        Plate
    };

    enum class PlateLocation
    {
        OnRack = 0,
        InHand,
        OnTable
    };

    int findTargetStation() const;
    void updateHighlight();
    void handleInteract();
    // === [本步新增：防止手满无处放] begin ===
    bool hasEmptyTable() const;
    // === [本步新增：防止手满无处放] end ===
    void interactWithEggCrate();
    void interactWithPlateRack();
    void interactWithEmptyTable(int tableIndex);
    void refreshVisuals();

    static constexpr float kPlayerHalfSize = 18.0f;

    cocos2d::DrawNode *player_ = nullptr;
    cocos2d::Rect floorRect_;
    std::vector<cocos2d::Rect> obstacles_;

    bool moveRight_ = false;
    bool moveLeft_ = false;
    bool moveUp_ = false;
    bool moveDown_ = false;

    cocos2d::Vec2 facing_ = cocos2d::Vec2(0.0f, 1.0f);
    cocos2d::DrawNode *facingMarker_ = nullptr;
    cocos2d::DrawNode *highlightNode_ = nullptr;
    cocos2d::DrawNode *itemsNode_ = nullptr;
    cocos2d::Label *handStatusLabel_ = nullptr;
    cocos2d::Label *feedbackLabel_ = nullptr;
    cocos2d::Label *rackLabel_ = nullptr;
    std::vector<cocos2d::Label *> tableItemLabels_;
    cocos2d::Label *handItemLabel_ = nullptr;

    std::vector<Station> stations_;
    int selectedStationIndex_ = -1;
    bool interactKeyDown_ = false;

    HandKind handKind_ = HandKind::None;
    nmk::Item heldFood_;
    nmk::PlateId heldPlateId_ = nmk::kInvalidPlateId;

    nmk::EggCrate eggCrate_;
    std::vector<nmk::EmptyTable> emptyTables_;
    std::vector<nmk::PlateId> tablePlateIds_;
    nmk::PlateSystem plateSystem_;
    std::vector<PlateLocation> plateLocations_;
    std::string feedbackText_ = "Walk with WASD, face a station, press E to interact.";
};
