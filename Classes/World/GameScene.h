#pragma once

#include "cocos2d.h"
#include "Gameplay/RiceBin.h"
#include "Gameplay/BeefBox.h"
#include "Gameplay/CuttingBoard.h"
#include "Gameplay/EggCrate.h"
#include "Gameplay/EmptyTable.h"
#include "Gameplay/FryingPan.h"
#include "Gameplay/PlatingStation.h"
#include "Gameplay/TrashBin.h"
#include "Gameplay/WokStation.h"
#include "Plates/PlateSystem.h" // C 的餐盘状态与盘号
#include "Plates/OrderBook.h" // C 的订单簿：负责订单核对、消单和总分
#include "World/KitchenLayout.h"
#include "World/RoundState.h"

#include <array>
#include <deque>
#include <string>
#include <vector>

class GameScene : public cocos2d::Scene
{
public:
    CREATE_FUNC(GameScene);

    bool init() override;
    void update(float dt) override;

private:
    // 手持物品类别：空手 / 食物（来自 B） / 盘子（来自 C）
    enum class HandKind
    {
        None = 0,
        Food,
        Plate
    };

    // A 统一维护每只盘号的物理位置，确保同一盘号同一时刻只在一个位置
    enum class PlateLocation
    {
        OnRack = 0,     // 在净盘架
        InHand,         // 在玩家手中
        OnTable,        // 暂存在 6 张空桌之一
        AtPlating,      // 放在装盘台
        AwaitingReturn, // 已交单，等待 3 秒回收计时
        InReturn,       // 回到脏盘回收台等待领取
        InSink          // 正在洗盘水槽中
    };

    // 每张空桌上的 3D 物品挂件（食材/成品模型 + 盘子模型）
    struct TableVisualNodes
    {
        cocos2d::Sprite3D* food = nullptr;
        cocos2d::Sprite3D* plate = nullptr;
        cocos2d::Vec3 position;
    };

    // 场景构建与重开
    bool buildWorldVisuals(const cocos2d::Size& visibleSize);
    bool buildKitchenVisuals();
    void startLevel(nmk::LevelId level);
    void toggleFullscreen();
    void openLevelSelect();
    void openSettings();
    void returnHome();
    void selectLevel(nmk::LevelId level);
    void confirmLevel();
    void activateHomeFocus();
    void exitGame();
    nmk::LevelId level_ = nmk::LevelId::Rice;
    nmk::LevelId pendingLevel_ = nmk::LevelId::Rice;
    bool inHome_ = true;
    bool inSettings_ = false;
    bool inLevelMenu_ = false;
    int homeFocus_ = 0;
    bool f11KeyDown_ = false;
    bool fullscreen_ = false;
    float windowedWidth_ = 960.0f;
    float windowedHeight_ = 640.0f;
    cocos2d::Node* kitchen_ = nullptr; // 只在切换地图时重建，角色和 HUD 复用
    void buildStationDecor(const nmk::StationCell& cell);
    bool buildHudVisuals(const cocos2d::Size& visibleSize);
    void resetScene();
    void addNextOrder();
    void stopInput();
    nmk::RoundState round_;
    int nextDish_ = 0;       // 下一张订单在轮换表中的位置
    float refillIn_ = 0.0f; // 补单的等待时间
    bool pauseKeyDown_ = false;
    bool interactPending_ = false; // 先推进本帧倒计时，再处理 E


    // 按键、交互分派与状态同步
    void setMoveKey(cocos2d::EventKeyboard::KeyCode key, bool isPressed);
    void handleInteract();
    void takeIngredient(nmk::StationKind kind);
    void interactWithBoard();
    void interactWithWok(int wokIndex);
    void interactWithPlateRack();
    void interactWithPlatingStation();
    // === [本步新增：持盘取菜和焦食装盘] begin ===
    bool tryPlateFood(nmk::PlateId plateId, const nmk::Item& food);
    // === [本步新增：持盘取菜和焦食装盘] end ===
    void plateHeldFood(nmk::PlateId plateId);
    void interactWithServingCounter(); // A 只接收操作与维护盘位置，交单和得分调用 C 的 OrderBook
    void interactWithDirtyReturn();
    void interactWithWashSink();
    void interactWithTrashBin();
    void interactWithEmptyTable(int tableIndex);
    void syncReturnedPlates();

    // 视觉刷新与统计辅助
    void refreshVisuals();
    void refreshProgressBars();
    bool checkPlateConservation(std::size_t& outRack,
                                std::size_t& outHand,
                                std::size_t& outTable,
                                std::size_t& outPlating,
                                std::size_t& outAwaiting,
                                std::size_t& outReturn,
                                std::size_t& outSink) const;

    // 3D 世界节点
    cocos2d::Node* world_ = nullptr;
    cocos2d::Camera* worldCamera_ = nullptr;
    cocos2d::Node* hudRoot_ = nullptr;
    cocos2d::Node* chef_ = nullptr;
    cocos2d::Sprite3D* markerRing_ = nullptr;
    cocos2d::DirectionLight* dirLight_ = nullptr;
    cocos2d::AmbientLight* ambLight_ = nullptr;

    // 手持 3D 挂件
    cocos2d::Sprite3D* handFoodNode_ = nullptr;
    cocos2d::Sprite3D* handPlateNode_ = nullptr;

    // 地图各工位动态 3D 挂件
    std::array<TableVisualNodes, 6> tableVisuals_{};
    std::array<cocos2d::Sprite3D*, 2> wokFoodNodes_{};
    std::array<cocos2d::Vec3, 2> wokPositions_{};
    float boardX_ = 0.0f;
    float boardZ_ = 0.0f;
    float platingX_ = 0.0f;
    float platingZ_ = 0.0f;
    float sinkX_ = 0.0f;
    float sinkZ_ = 0.0f;
    cocos2d::Sprite3D* platingPlateNode_ = nullptr;
    std::vector<cocos2d::Sprite3D*> rackPlateNodes_;
    std::vector<cocos2d::Sprite3D*> returnPlateNodes_;
    cocos2d::Sprite3D* sinkPlateNode_ = nullptr;

    // 每个工位和每张票只创建一次文字节点，刷新时直接更新内容。
    cocos2d::Label* topHudLabel_ = nullptr;
    cocos2d::Label* levelLabel_ = nullptr;
    cocos2d::Label* clockLabel_ = nullptr;
    std::array<cocos2d::Label*, 2> ordersHud_{};
    std::array<cocos2d::Label*, 2> recipesHud_{};
    std::array<cocos2d::Label*, 2> timesHud_{};
    cocos2d::DrawNode* progressDraw_ = nullptr;
    std::array<cocos2d::Label*, 2> wokProgressLabels_{};
    cocos2d::Label* boardProgressLabel_ = nullptr;
    cocos2d::Label* sinkProgressLabel_ = nullptr;
    cocos2d::Label* bottomStatusLabel_ = nullptr;
    cocos2d::Label* feedbackLabel_ = nullptr;
    cocos2d::DrawNode* curtain_ = nullptr; // 暂停与结算共用的遮罩
    cocos2d::Label* resultTitle_ = nullptr;
    cocos2d::Label* resultText_ = nullptr;
    cocos2d::Menu* pauseMenu_ = nullptr;
    cocos2d::Menu* resultMenu_ = nullptr;
    cocos2d::Node* homePage_ = nullptr;
    cocos2d::Node* settingsPage_ = nullptr;
    cocos2d::Node* levelPage_ = nullptr;
    cocos2d::Label* homeStartLabel_ = nullptr;
    cocos2d::Label* homeSettingsLabel_ = nullptr;
    cocos2d::Label* homeExitLabel_ = nullptr;
    cocos2d::Label* settingsFullscreenLabel_ = nullptr;
    cocos2d::Label* levelRiceLabel_ = nullptr;
    cocos2d::Label* levelGrillLabel_ = nullptr;
    cocos2d::Label* levelConfirmLabel_ = nullptr;

    // 移动与按键状态
    float playerX_ = nmk::kLevel1SpawnX;
    float playerZ_ = nmk::kLevel1SpawnZ;
    float faceX_ = 0.0f;
    float faceZ_ = 1.0f;
    bool moveLeft_ = false;
    bool moveRight_ = false;
    bool moveUp_ = false;
    bool moveDown_ = false;
    bool interactKeyDown_ = false;
    bool workKeyDown_ = false;
    bool resetKeyDown_ = false;

    // 工位列表与当前选中的单一工位下标
    std::vector<nmk::StationCell> stations_;
    int selectedStationIndex_ = -1;

    // 玩家手持物品（由 A 管理位置，B/C 分别提供 Food 与 PlateId）
    HandKind handKind_ = HandKind::None;
    nmk::Item heldFood_;
    nmk::PlateId heldPlateId_ = nmk::kInvalidPlateId;

    // B 的规则模块对象
    nmk::RiceBin riceBin_;
    nmk::BeefBox beefBox_;
    nmk::CuttingBoard board_;
    cocos2d::Sprite3D* boardFood_ = nullptr;
    nmk::EggCrate eggCrate_;
    std::vector<nmk::EmptyTable> emptyTables_;
    std::array<nmk::WokStation, 2> woks_{};
    nmk::PlatingStation platingStation_;
    nmk::TrashBin trashBin_;

    // C 的餐盘系统与 A 的统一位置表
    nmk::PlateSystem plateSystem_;
    std::vector<PlateLocation> plateLocations_;
    std::vector<nmk::PlateId> tablePlateIds_;
    std::deque<nmk::PlateId> returnQueue_;

    nmk::OrderBook orderBook_; // C 的订单对象；总分只存这一处，A 不再另外保存 score_
    int servedCount_ = 0; // A 记录本局成功交付次数，用于 HUD；只在 C 返回 Ok 后增加
    std::string selfCheckSummary_;
    std::string feedbackText_;
};
