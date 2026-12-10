#include "World/GameScene.h"
#include "Gameplay/FoodSelfCheck.h"
#include "Gameplay/FoodTypes.h"
#include "Gameplay/PickupSelfCheck.h"
#include <algorithm>
#include <cmath>
#include <limits>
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
    const bool pickupOk = nmk::RunPickupSelfCheck();
    CCLOG("Stage 2 - food: %s, plates: %s, pickup: %s",
          foodOk ? "PASS" : "FAIL",
          platesOk ? "PASS" : "FAIL",
          pickupOk ? "PASS" : "FAIL");

    std::string text = "Night Market - A (Stage 2)";
    text += foodOk ? "\nFood: PASS" : "\nFood: FAIL";
    text += platesOk ? " | Plate: PASS" : " | Plate: FAIL";
    text += pickupOk ? " | Pickup: PASS" : " | Pickup: FAIL";

    auto title = cocos2d::Label::createWithSystemFont(
        text, "Arial", 18);
    if (title == nullptr)
    {
        return false;
    }

    const auto size = cocos2d::Director::getInstance()->getVisibleSize();
    const auto origin = cocos2d::Director::getInstance()->getVisibleOrigin();
    title->setPosition(origin.x + size.width / 2,
                       origin.y + size.height - 36.0f);
    addChild(title, 3);

    floorRect_ = cocos2d::Rect(origin.x + 60.0f,
                               origin.y + 72.0f,
                               size.width - 120.0f,
                               size.height - 144.0f);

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
    const cocos2d::Rect wallRect(origin.x + 140.0f, origin.y + 420.0f, 180.0f, 36.0f);
    obstacles_.push_back(wallRect);

    sceneMap->drawSolidRect(
        cocos2d::Vec2(wallRect.getMinX(), wallRect.getMinY()),
        cocos2d::Vec2(wallRect.getMaxX(), wallRect.getMaxY()),
        cocos2d::Color4F(0.42f, 0.42f, 0.46f, 1.0f));
    sceneMap->drawRect(
        cocos2d::Vec2(wallRect.getMinX(), wallRect.getMinY()),
        cocos2d::Vec2(wallRect.getMaxX(), wallRect.getMaxY()),
        cocos2d::Color4F(0.65f, 0.65f, 0.70f, 1.0f));

    auto wallLabel = cocos2d::Label::createWithSystemFont("Wall", "Arial", 16);
    if (wallLabel != nullptr)
    {
        wallLabel->setPosition(wallRect.getMidX(), wallRect.getMidY());
        addChild(wallLabel, 1);
    }

    stations_.clear();
    emptyTables_.assign(2, nmk::EmptyTable{});
    tablePlateIds_.assign(2, nmk::kInvalidPlateId);
    tableItemLabels_.clear();
    plateSystem_.reset();
    plateLocations_.assign(plateSystem_.plateCount(), PlateLocation::OnRack);
    handKind_ = HandKind::None;
    heldFood_ = nmk::Item{};
    heldPlateId_ = nmk::kInvalidPlateId;

    const Station eggStation{
        StationKind::EggCrate,
        cocos2d::Rect(origin.x + 150.0f, origin.y + 220.0f, 84.0f, 84.0f),
        -1,
        "Egg Crate"
    };
    const Station table1Station{
        StationKind::EmptyTable,
        cocos2d::Rect(origin.x + 400.0f, origin.y + 370.0f, 84.0f, 84.0f),
        0,
        "Table 1"
    };
    const Station table2Station{
        StationKind::EmptyTable,
        cocos2d::Rect(origin.x + 500.0f, origin.y + 370.0f, 84.0f, 84.0f),
        1,
        "Table 2"
    };
    const Station rackStation{
        StationKind::PlateRack,
        cocos2d::Rect(origin.x + 720.0f, origin.y + 220.0f, 84.0f, 84.0f),
        -1,
        "Plate Rack"
    };

    stations_.push_back(eggStation);
    stations_.push_back(table1Station);
    stations_.push_back(table2Station);
    stations_.push_back(rackStation);

    for (const auto &station : stations_)
    {
        obstacles_.push_back(station.rect);

        cocos2d::Color4F fillColor(0.72f, 0.49f, 0.26f, 1.0f);
        cocos2d::Color4F borderColor(0.90f, 0.72f, 0.48f, 1.0f);
        if (station.kind == StationKind::EggCrate)
        {
            fillColor = cocos2d::Color4F(0.76f, 0.64f, 0.22f, 1.0f);
            borderColor = cocos2d::Color4F(0.96f, 0.86f, 0.42f, 1.0f);
        }
        else if (station.kind == StationKind::PlateRack)
        {
            fillColor = cocos2d::Color4F(0.28f, 0.50f, 0.68f, 1.0f);
            borderColor = cocos2d::Color4F(0.54f, 0.78f, 0.96f, 1.0f);
        }

        const cocos2d::Vec2 sMin(station.rect.getMinX(), station.rect.getMinY());
        const cocos2d::Vec2 sMax(station.rect.getMaxX(), station.rect.getMaxY());
        sceneMap->drawSolidRect(sMin, sMax, fillColor);
        sceneMap->drawRect(sMin, sMax, borderColor);

        auto nameLabel = cocos2d::Label::createWithSystemFont(station.label, "Arial", 14);
        if (nameLabel != nullptr)
        {
            nameLabel->setPosition(station.rect.getMidX(), station.rect.getMaxY() - 14.0f);
            addChild(nameLabel, 2);
        }

        if (station.kind == StationKind::EmptyTable)
        {
            auto itemLabel = cocos2d::Label::createWithSystemFont("Empty", "Arial", 13);
            if (itemLabel != nullptr)
            {
                itemLabel->setPosition(station.rect.getMidX(), station.rect.getMinY() + 24.0f);
                addChild(itemLabel, 2);
                tableItemLabels_.push_back(itemLabel);
            }
        }
        else if (station.kind == StationKind::PlateRack)
        {
            rackLabel_ = cocos2d::Label::createWithSystemFont("", "Arial", 12);
            if (rackLabel_ != nullptr)
            {
                rackLabel_->setPosition(station.rect.getMidX(), station.rect.getMinY() + 24.0f);
                addChild(rackLabel_, 2);
            }
        }
    }

    addChild(sceneMap, 0);

    highlightNode_ = cocos2d::DrawNode::create();
    if (highlightNode_ == nullptr)
    {
        return false;
    }
    addChild(highlightNode_, 2);

    itemsNode_ = cocos2d::DrawNode::create();
    if (itemsNode_ == nullptr)
    {
        return false;
    }
    addChild(itemsNode_, 2);

    player_ = cocos2d::DrawNode::create();
    if (player_ == nullptr)
    {
        return false;
    }

    player_->drawSolidRect(
        cocos2d::Vec2(-kPlayerHalfSize, -kPlayerHalfSize),
        cocos2d::Vec2(kPlayerHalfSize, kPlayerHalfSize),
        cocos2d::Color4F::GREEN);
    player_->setPosition(origin.x + 492.0f,
                         origin.y + 160.0f);
    addChild(player_, 1);

    facingMarker_ = cocos2d::DrawNode::create();
    if (facingMarker_ == nullptr)
    {
        return false;
    }
    facingMarker_->drawSolidRect(
        cocos2d::Vec2(-5.0f, -5.0f),
        cocos2d::Vec2(5.0f, 5.0f),
        cocos2d::Color4F::YELLOW);
    facingMarker_->setPosition(facing_ * (kPlayerHalfSize - 4.0f));
    player_->addChild(facingMarker_, 1);

    handItemLabel_ = cocos2d::Label::createWithSystemFont("", "Arial", 12);
    if (handItemLabel_ != nullptr)
    {
        handItemLabel_->setPosition(0.0f, kPlayerHalfSize + 12.0f);
        player_->addChild(handItemLabel_, 2);
    }

    handStatusLabel_ = cocos2d::Label::createWithSystemFont("", "Arial", 16);
    if (handStatusLabel_ != nullptr)
    {
        handStatusLabel_->setPosition(origin.x + size.width / 2, origin.y + 44.0f);
        addChild(handStatusLabel_, 3);
    }

    feedbackLabel_ = cocos2d::Label::createWithSystemFont("", "Arial", 15);
    if (feedbackLabel_ != nullptr)
    {
        feedbackLabel_->setColor(cocos2d::Color3B(255, 230, 120));
        feedbackLabel_->setPosition(origin.x + size.width / 2, origin.y + 18.0f);
        addChild(feedbackLabel_, 3);
    }

    auto keyboard = cocos2d::EventListenerKeyboard::create();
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
    };

    keyboard->onKeyReleased = [this](cocos2d::EventKeyboard::KeyCode key, cocos2d::Event*)
    {
        setMoveKey(key, false);
        if (key == cocos2d::EventKeyboard::KeyCode::KEY_E)
        {
            interactKeyDown_ = false;
        }
    };

    getEventDispatcher()->addEventListenerWithSceneGraphPriority(keyboard, this);
    scheduleUpdate();

    selectedStationIndex_ = findTargetStation();
    updateHighlight();
    refreshVisuals();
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

int GameScene::findTargetStation() const
{
    const cocos2d::Vec2 playerPos = player_->getPosition();
    const float reachPadding = 26.0f;
    const cocos2d::Rect reachBox(
        playerPos.x - (kPlayerHalfSize + reachPadding),
        playerPos.y - (kPlayerHalfSize + reachPadding),
        (kPlayerHalfSize + reachPadding) * 2.0f,
        (kPlayerHalfSize + reachPadding) * 2.0f);

    const cocos2d::Vec2 probePos = playerPos + facing_ * (kPlayerHalfSize + 18.0f);

    int bestIndex = -1;
    float bestDistSq = std::numeric_limits<float>::max();

    for (int i = 0; i < static_cast<int>(stations_.size()); ++i)
    {
        const cocos2d::Rect &rect = stations_[i].rect;
        if (!reachBox.intersectsRect(rect))
        {
            continue;
        }

        cocos2d::Vec2 toStation(rect.getMidX() - playerPos.x,
                                rect.getMidY() - playerPos.y);
        if (toStation.lengthSquared() > 1e-4f)
        {
            toStation.normalize();
        }
        if (facing_.dot(toStation) < 0.25f)
        {
            continue;
        }

        const float clampedX = std::max(rect.getMinX(), std::min(probePos.x, rect.getMaxX()));
        const float clampedY = std::max(rect.getMinY(), std::min(probePos.y, rect.getMaxY()));
        const float dx = probePos.x - clampedX;
        const float dy = probePos.y - clampedY;
        const float distSq = dx * dx + dy * dy;

        if (distSq < bestDistSq)
        {
            bestDistSq = distSq;
            bestIndex = i;
        }
    }

    return bestIndex;
}

void GameScene::updateHighlight()
{
    highlightNode_->clear();
    if (selectedStationIndex_ < 0 || selectedStationIndex_ >= static_cast<int>(stations_.size()))
    {
        return;
    }

    const cocos2d::Rect &rect = stations_[selectedStationIndex_].rect;
    for (float pad : {2.0f, 4.0f, 6.0f})
    {
        highlightNode_->drawRect(
            cocos2d::Vec2(rect.getMinX() - pad, rect.getMinY() - pad),
            cocos2d::Vec2(rect.getMaxX() + pad, rect.getMaxY() + pad),
            cocos2d::Color4F::YELLOW);
    }
}

// === [本步新增：防止手满无处放] begin ===
bool GameScene::hasEmptyTable() const
{
    for (std::size_t index = 0; index < emptyTables_.size(); ++index)
    {
        if (emptyTables_[index].IsEmpty() && tablePlateIds_[index] == nmk::kInvalidPlateId)
        {
            return true;
        }
    }
    return false;
}
// === [本步新增：防止手满无处放] end ===

void GameScene::handleInteract()
{
    selectedStationIndex_ = findTargetStation();
    if (selectedStationIndex_ < 0 || selectedStationIndex_ >= static_cast<int>(stations_.size()))
    {
        feedbackText_ = "No station targeted. Move closer and face a station.";
        refreshVisuals();
        return;
    }

    const Station &target = stations_[selectedStationIndex_];
    // === [本步新增：防止手满无处放] begin ===
    const bool isSupply = target.kind == StationKind::EggCrate ||
                          target.kind == StationKind::PlateRack;
    if (isSupply && handKind_ == HandKind::None && !hasEmptyTable())
    {
        feedbackText_ = "All tables are full. Pick up an item from a table first.";
        refreshVisuals();
        return;
    }
    // === [本步新增：防止手满无处放] end ===

    if (target.kind == StationKind::EggCrate)
    {
        interactWithEggCrate();
    }
    else if (target.kind == StationKind::PlateRack)
    {
        interactWithPlateRack();
    }
    else if (target.kind == StationKind::EmptyTable)
    {
        interactWithEmptyTable(target.tableIndex);
    }

    refreshVisuals();
}

void GameScene::interactWithEggCrate()
{
    if (handKind_ == HandKind::Plate)
    {
        feedbackText_ = "Refused: Hand holds Plate #" + std::to_string(heldPlateId_) + ", cannot take Egg.";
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
        feedbackText_ = "Refused: Hand already holds food (" + std::string(nmk::ToString(result)) + ").";
    }
}

void GameScene::interactWithPlateRack()
{
    if (handKind_ == HandKind::Food)
    {
        feedbackText_ = "Refused: Hand holds Raw Egg, cannot take a Plate.";
        return;
    }
    if (handKind_ == HandKind::Plate)
    {
        feedbackText_ = "Refused: Hand already holds Plate #" + std::to_string(heldPlateId_) + ".";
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
        rackIds.empty() ? nullptr : rackIds.data(),
        rackIds.size(),
        &pickedId);

    if (result == nmk::PlateResult::Ok)
    {
        plateLocations_[pickedId] = PlateLocation::InHand;
        handKind_ = HandKind::Plate;
        heldPlateId_ = pickedId;
        feedbackText_ = "Picked up Clean Plate #" + std::to_string(pickedId) + " from Rack.";
    }
    else
    {
        feedbackText_ = "Refused: No clean plate left on Rack (" + std::string(nmk::ToString(result)) + ").";
    }
}

void GameScene::interactWithEmptyTable(int tableIndex)
{
    if (tableIndex < 0 || tableIndex >= static_cast<int>(emptyTables_.size()))
    {
        return;
    }

    nmk::EmptyTable &table = emptyTables_[tableIndex];
    nmk::PlateId &tablePlateId = tablePlateIds_[tableIndex];
    const std::string tableName = "Table " + std::to_string(tableIndex + 1);

    if (handKind_ == HandKind::Food)
    {
        if (tablePlateId != nmk::kInvalidPlateId)
        {
            feedbackText_ = "Refused: " + tableName + " already has Plate #" + std::to_string(tablePlateId) + ".";
            return;
        }

        const nmk::FoodResult result = table.Put(heldFood_);
        if (result == nmk::FoodResult::Ok)
        {
            heldFood_ = nmk::Item{};
            handKind_ = HandKind::None;
            feedbackText_ = "Put Raw Egg on " + tableName + ".";
        }
        else
        {
            feedbackText_ = "Refused: " + tableName + " already has Egg (" + std::string(nmk::ToString(result)) + ").";
        }
        return;
    }

    if (handKind_ == HandKind::Plate)
    {
        if (!table.IsEmpty())
        {
            feedbackText_ = "Refused: " + tableName + " already has Egg, cannot put Plate #" + std::to_string(heldPlateId_) + ".";
            return;
        }
        if (tablePlateId != nmk::kInvalidPlateId)
        {
            feedbackText_ = "Refused: " + tableName + " already has Plate #" + std::to_string(tablePlateId) + ".";
            return;
        }

        tablePlateId = heldPlateId_;
        plateLocations_[heldPlateId_] = PlateLocation::OnTable;
        heldPlateId_ = nmk::kInvalidPlateId;
        handKind_ = HandKind::None;
        feedbackText_ = "Put Plate #" + std::to_string(tablePlateId) + " on " + tableName + ".";
        return;
    }

    // 空手尝试从桌面取回（食材或同盘号）
    if (!table.IsEmpty())
    {
        const nmk::FoodResult result = table.Take(heldFood_);
        if (result == nmk::FoodResult::Ok)
        {
            handKind_ = HandKind::Food;
            feedbackText_ = "Took Raw Egg back from " + tableName + ".";
        }
        else
        {
            feedbackText_ = "Refused: Cannot take Egg (" + std::string(nmk::ToString(result)) + ").";
        }
        return;
    }

    if (tablePlateId != nmk::kInvalidPlateId)
    {
        heldPlateId_ = tablePlateId;
        tablePlateId = nmk::kInvalidPlateId;
        plateLocations_[heldPlateId_] = PlateLocation::InHand;
        handKind_ = HandKind::Plate;
        feedbackText_ = "Took Plate #" + std::to_string(heldPlateId_) + " back from " + tableName + ".";
        return;
    }

    feedbackText_ = tableName + " is empty.";
}

void GameScene::refreshVisuals()
{
    itemsNode_->clear();

    if (handKind_ == HandKind::Food)
    {
        if (handItemLabel_ != nullptr)
        {
            handItemLabel_->setString("Egg");
        }
    }
    else if (handKind_ == HandKind::Plate)
    {
        if (handItemLabel_ != nullptr)
        {
            handItemLabel_->setString("P#" + std::to_string(heldPlateId_));
        }
    }
    else if (handItemLabel_ != nullptr)
    {
        handItemLabel_->setString("");
    }

    for (const auto &station : stations_)
    {
        if (station.kind != StationKind::EmptyTable)
        {
            continue;
        }

        const int idx = station.tableIndex;
        const cocos2d::Vec2 center(station.rect.getMidX(), station.rect.getMidY() - 6.0f);

        if (!emptyTables_[idx].IsEmpty())
        {
            itemsNode_->drawSolidCircle(center, 12.0f, 0.0f, 16, cocos2d::Color4F(0.98f, 0.90f, 0.55f, 1.0f));
            if (idx < static_cast<int>(tableItemLabels_.size()))
            {
                tableItemLabels_[idx]->setString("Raw Egg");
            }
        }
        else if (tablePlateIds_[idx] != nmk::kInvalidPlateId)
        {
            itemsNode_->drawSolidCircle(center, 14.0f, 0.0f, 20, cocos2d::Color4F(0.92f, 0.96f, 1.0f, 1.0f));
            if (idx < static_cast<int>(tableItemLabels_.size()))
            {
                tableItemLabels_[idx]->setString("Plate #" + std::to_string(tablePlateIds_[idx]));
            }
        }
        else if (idx < static_cast<int>(tableItemLabels_.size()))
        {
            tableItemLabels_[idx]->setString("Empty");
        }
    }

    if (rackLabel_ != nullptr)
    {
        std::string rackText = "Rack:";
        bool anyOnRack = false;
        for (std::size_t id = 0; id < plateLocations_.size(); ++id)
        {
            if (plateLocations_[id] == PlateLocation::OnRack)
            {
                rackText += " #" + std::to_string(id);
                anyOnRack = true;
            }
        }
        if (!anyOnRack)
        {
            rackText += " Empty";
        }
        rackLabel_->setString(rackText);
    }

    if (handStatusLabel_ != nullptr)
    {
        std::string handText = "Hand: Empty";
        if (handKind_ == HandKind::Food)
        {
            handText = "Hand: Raw Egg";
        }
        else if (handKind_ == HandKind::Plate)
        {
            handText = "Hand: Clean Plate #" + std::to_string(heldPlateId_);
        }

        std::string targetText = "None";
        if (selectedStationIndex_ >= 0 && selectedStationIndex_ < static_cast<int>(stations_.size()))
        {
            targetText = stations_[selectedStationIndex_].label;
        }
        handStatusLabel_->setString(handText + "   |   Target: " + targetText + "   (Press E)");
    }

    if (feedbackLabel_ != nullptr)
    {
        feedbackLabel_->setString(feedbackText_);
    }
}

void GameScene::update(float dt)
{
    const float x = (moveRight_ ? 1.0f : 0.0f)
                  - (moveLeft_  ? 1.0f : 0.0f);
    const float y = (moveUp_    ? 1.0f : 0.0f)
                  - (moveDown_  ? 1.0f : 0.0f);

    if (x != 0.0f || y != 0.0f)
    {
        facing_.set(x, y);
        facing_.normalize();
        if (facingMarker_ != nullptr)
        {
            facingMarker_->setPosition(facing_ * (kPlayerHalfSize - 4.0f));
        }

        // === [本步新增：统一斜向与直行速度] begin ===
        const float speed = 220.0f;
        const cocos2d::Vec2 step = facing_ * (speed * dt);
        const float nextX = player_->getPositionX() + step.x;
        if (canMoveTo(nextX, player_->getPositionY()))
        {
            player_->setPositionX(nextX);
        }

        const float nextY = player_->getPositionY() + step.y;
        if (canMoveTo(player_->getPositionX(), nextY))
        {
            player_->setPositionY(nextY);
        }
        // === [本步新增：统一斜向与直行速度] end ===
    }

    const int nextTarget = findTargetStation();
    if (nextTarget != selectedStationIndex_)
    {
        selectedStationIndex_ = nextTarget;
        updateHighlight();
        refreshVisuals();
    }
}
