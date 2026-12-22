#include "World/GameScene.h"
#include "World/KitchenText.h"
#include "Gameplay/FoodRules.h"
#include "Plates/ScoreRules.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace
{
using namespace cocos2d;
const Color3B cream(255, 240, 215), mint(122, 229, 192), gold(247, 188, 113);
const Color3B tomato(191, 68, 53);
const Color4F panel(43.0f / 255.0f, 34.0f / 255.0f, 49.0f / 255.0f, 0.96f);
const Color4F ticket(255.0f / 255.0f, 240.0f / 255.0f, 215.0f / 255.0f, 1.0f);
const Color4F ticketShadow(0.0f, 0.0f, 0.0f, 0.28f);
const Color4F ticketBorder(0.45f, 0.31f, 0.22f, 1.0f);
const Color4F barTrack(0.08f, 0.14f, 0.16f, 1.0f);
const Color4F heatAmber(1.0f, 0.67f, 0.26f, 1.0f);
const Color4F heatGreen(0.25f, 0.82f, 0.63f, 1.0f);
const Color4F heatRed(1.0f, 0.32f, 0.24f, 1.0f);

// 只描述操作，是否匹配仍由 C 的 CheckRecipe 判断。
const char* Directions(nmk::DishId id)
{
    using nmk::DishId;
    switch (id)
    {
    case DishId::FriedEgg: return "鸡蛋煎熟";
    case DishId::FriedRice: return "米饭炒熟";
    case DishId::EggFriedRice: return "米饭和鸡蛋同炒";
    case DishId::BeefFriedRice: return "牛肉切丁，和米饭同炒";
    case DishId::BeefEggFriedRice: return "牛肉切丁，和饭、蛋同炒";
    case DishId::GrilledPepper: return "青椒直接烤熟";
    case DishId::GrilledMushroom: return "香菇切好再烤";
    case DishId::PepperBeefSkewer: return "牛肉切好，与青椒同烤";
    case DishId::MushroomBeefSkewer: return "牛肉、香菇都切好再同烤";
    default: return "";
    }
}

void RoundedRect(DrawNode* draw, const Rect& rect, float radius, const Color4F& color)
{
    if (draw == nullptr || radius <= 0.0f)
    {
        if (draw != nullptr) draw->drawSolidRect(rect.origin, rect.origin + rect.size, color);
        return;
    }
    const float left = rect.origin.x;
    const float right = rect.origin.x + rect.size.width;
    const float bottom = rect.origin.y;
    const float top = rect.origin.y + rect.size.height;
    draw->drawSolidRect({left + radius, bottom}, {right - radius, top}, color);
    draw->drawSolidRect({left, bottom + radius}, {right, top - radius}, color);
    draw->drawSolidCircle({left + radius, bottom + radius}, radius, 0, 16, color);
    draw->drawSolidCircle({right - radius, bottom + radius}, radius, 0, 16, color);
    draw->drawSolidCircle({left + radius, top - radius}, radius, 0, 16, color);
    draw->drawSolidCircle({right - radius, top - radius}, radius, 0, 16, color);
}
}

// 固定 960×640 设计坐标。顶部显示两张订单卡和局时，工位旁显示加工进度，底部显示手持物和反馈。
bool GameScene::buildHudVisuals(const cocos2d::Size& visibleSize)
{
    using namespace cocos2d;
    hudRoot_ = Node::create();
    if (!hudRoot_) return false;
    addChild(hudRoot_, 2);
    auto* background = DrawNode::create();
    curtain_ = DrawNode::create();
    if (!background || !curtain_) return false;
    hudRoot_->addChild(background, 2);
    hudRoot_->addChild(curtain_, 8);
    progressDraw_ = DrawNode::create();
    if (!progressDraw_) return false;
    hudRoot_->addChild(progressDraw_, 3);

    bool ok = true;
    auto label = [this, &ok](float x, float y, float size, Color3B color,
                             const char* text = "", int layer = 4)
    {
        auto* node = Label::createWithSystemFont(text, "Microsoft YaHei", size);
        if (!node) { ok = false; return node; }
        node->setPosition(x, y);
        node->setColor(color);
        hudRoot_->addChild(node, layer);
        return node;
    };

    for (int i = 0; i < 2; ++i)
    {
        const float x = 135.0f + i*270;
        RoundedRect(background, Rect(x - 128, 542, 256, 90), 14.0f, ticketShadow);
        RoundedRect(background, Rect(x - 126, 544, 252, 86), 14.0f, ticketBorder);
        RoundedRect(background, Rect(x - 123, 547, 246, 80), 12.0f, ticket);
        ordersHud_[i] = label(x - 108, 613, 19, Color3B(43, 34, 49));
        recipesHud_[i] = label(x - 108, 590, 14, Color3B(91, 60, 47));
        timesHud_[i] = label(x - 108, 568, 14, Color3B(191, 68, 53));
        ordersHud_[i]->setAnchorPoint({0.0f, 0.5f});
        recipesHud_[i]->setAnchorPoint({0.0f, 0.5f});
        timesHud_[i]->setAnchorPoint({0.0f, 0.5f});
        ordersHud_[i]->enableBold();
    }
    background->drawSolidRect({656,546},{952,632},panel);
    levelLabel_ = label(804,616,15,gold);
    clockLabel_ = label(804,589,22,cream);
    topHudLabel_ = label(804,562,14,mint);
    levelLabel_->setVisible(false);
    topHudLabel_->setVisible(false);

    background->drawSolidRect({0,0},{960,64},panel);
    bottomStatusLabel_ = label(480,43,16,cream);
    feedbackLabel_ = label(480,18,15,gold);

    // 两处加热位、砧板和水槽各创建一次进度标签，位置每帧跟随对应工位。
    auto makeProgressLabel = [&]() -> Label*
    {
        auto* node = label(0.0f, 0.0f, 10, gold);
        if (node)
        {
            node->setAlignment(TextHAlignment::CENTER);
            node->setLineHeight(10.0f);
            node->setVisible(false);
        }
        return node;
    };
    for (int i = 0; i < 2; ++i)
    {
        wokProgressLabels_[i] = makeProgressLabel();
    }
    boardProgressLabel_ = makeProgressLabel();
    sinkProgressLabel_ = makeProgressLabel();

    // 阶段 7：主页 / 设置 / 选摊三层。按钮用 MenuItemLabel，鼠标和键盘都走同一组回调。
    auto makeText = [&ok](const char* text, float size, Color3B color) -> Label*
    {
        auto* node = Label::createWithSystemFont(text, "Microsoft YaHei", size);
        if (!node) { ok = false; return nullptr; }
        node->setColor(color);
        return node;
    };
    auto pageText = [&ok](Node* parent, float x, float y, float size,
                          Color3B color, const char* text) -> Label*
    {
        auto* node = Label::createWithSystemFont(text, "Microsoft YaHei", size);
        if (!node) { ok = false; return nullptr; }
        node->setPosition(x, y);
        node->setColor(color);
        parent->addChild(node);
        return node;
    };
    auto pageTextLeft = [&ok](Node* parent, float x, float y, float size,
                              Color3B color, const char* text) -> Label*
    {
        auto* node = Label::createWithSystemFont(text, "Microsoft YaHei", size);
        if (!node) { ok = false; return nullptr; }
        node->setAnchorPoint({0.0f, 0.5f});
        node->setPosition(x, y);
        node->setColor(color);
        parent->addChild(node);
        return node;
    };

    homePage_ = Node::create();
    settingsPage_ = Node::create();
    levelPage_ = Node::create();
    if (!homePage_ || !settingsPage_ || !levelPage_)
    {
        ok = false;
        return false;
    }
    addChild(homePage_, 9);
    addChild(settingsPage_, 9);
    addChild(levelPage_, 9);

    auto addPageBackground = [](Node* page)
    {
        auto* bg = DrawNode::create();
        if (bg)
        {
            bg->drawSolidRect({0, 0}, {960, 640},
                              {43.0f / 255.0f, 34.0f / 255.0f, 49.0f / 255.0f, 1.0f});
            page->addChild(bg);
        }
    };
    addPageBackground(settingsPage_);
    addPageBackground(levelPage_);

    // 主页直接用 B 的真实 3D 摊位做右侧背景：左侧压暗面板保证文字可读，
    // HUD 在主页整体隐藏，右侧保留真实厨师、雨棚、柜台和灯笼。
    auto* homeShade = DrawNode::create();
    auto* homePanel = DrawNode::create();
    if (homeShade && homePanel)
    {
        homeShade->drawSolidRect({0, 0}, {960, 640},
                                 {43.0f / 255.0f, 34.0f / 255.0f, 49.0f / 255.0f, 0.25f});
        homePanel->drawSolidRect({0, 0}, {400, 640},
                                 {43.0f / 255.0f, 34.0f / 255.0f, 49.0f / 255.0f, 1.0f});
        homePage_->addChild(homeShade);
        homePage_->addChild(homePanel);
    }
    auto* homeFade = cocos2d::Sprite::create("home_fade.png");
    if (homeFade)
    {
        homeFade->setAnchorPoint({0.0f, 0.0f});
        homeFade->setPosition(400.0f, 0.0f);
        homeFade->setScale(560.0f / 512.0f, 640.0f / 256.0f);
        homePage_->addChild(homeFade);
    }

    pageTextLeft(homePage_, 70, 490, 64, cream, "夜市厨房");
    pageTextLeft(homePage_, 72, 432, 15, gold, "N I G H T   M A R K E T   K I T C H E N");
    auto* homeAccent = DrawNode::create();
    if (homeAccent)
    {
        RoundedRect(homeAccent, Rect(64, 292, 320, 78), 10.0f, Color4F(0.13f, 0.10f, 0.14f, 0.55f));
        RoundedRect(homeAccent, Rect(64, 296, 320, 78), 10.0f,
                    Color4F(191.0f / 255.0f, 68.0f / 255.0f, 53.0f / 255.0f, 1.0f));
        homeAccent->drawSolidRect({80, 304}, {368, 308}, Color4F(0.82f, 0.36f, 0.31f, 1.0f));
        homePage_->addChild(homeAccent);
    }
    auto* homeMenu = Menu::create();
    homeStartLabel_ = makeText("开始营业", 30, cream);
    homeSettingsLabel_ = makeText("设置", 26, cream);
    homeExitLabel_ = makeText("退出", 26, cream);
    if (!homeMenu || !homeStartLabel_ || !homeSettingsLabel_ || !homeExitLabel_)
    {
        ok = false;
        return false;
    }
    auto* startItem = MenuItemLabel::create(homeStartLabel_, [this](Ref*) { homeFocus_ = 0; openLevelSelect(); });
    auto* settingsItem = MenuItemLabel::create(homeSettingsLabel_, [this](Ref*) { homeFocus_ = 1; openSettings(); });
    auto* exitItem = MenuItemLabel::create(homeExitLabel_, [this](Ref*) { homeFocus_ = 2; exitGame(); });
    startItem->setPosition(224, 335);
    settingsItem->setPosition(224, 268);
    exitItem->setPosition(224, 214);
    homeMenu->addChild(startItem);
    homeMenu->addChild(settingsItem);
    homeMenu->addChild(exitItem);
    homeMenu->setPosition(Vec2::ZERO);
    homePage_->addChild(homeMenu);
    pageTextLeft(homePage_, 70, 86, 14, gold, "Enter 确认   ↑↓ 选择   F11 切换全屏");

    pageText(settingsPage_, 480, 480, 42, cream, "设置");
    auto* settingsMenu = Menu::create();
    settingsFullscreenLabel_ = makeText("全屏：关", 24, cream);
    auto* fullscreenItem = MenuItemLabel::create(settingsFullscreenLabel_, [this](Ref*)
    {
        toggleFullscreen();
        refreshProgressBars();
    });
    auto* settingsBackLabel = makeText("返回", 24, cream);
    auto* settingsBackItem = MenuItemLabel::create(settingsBackLabel, [this](Ref*) { returnHome(); });
    if (!settingsMenu || !settingsFullscreenLabel_ || !settingsBackLabel)
    {
        ok = false;
        return false;
    }
    fullscreenItem->setPosition(480, 340);
    settingsBackItem->setPosition(480, 270);
    settingsMenu->addChild(fullscreenItem);
    settingsMenu->addChild(settingsBackItem);
    settingsMenu->setPosition(Vec2::ZERO);
    settingsPage_->addChild(settingsMenu);
    pageText(settingsPage_, 480, 92, 15, gold, "Enter / F11 切换全屏   Esc 返回");

    pageText(levelPage_, 480, 470, 42, cream, "选择摊位");
    auto* levelMenu = Menu::create();
    levelRiceLabel_ = makeText("1   街口炒饭摊", 26, cream);
    levelGrillLabel_ = makeText("2   巷尾炭烤摊", 26, cream);
    levelConfirmLabel_ = makeText("确认关卡", 26, gold);
    auto* levelBackLabel = makeText("返回主页", 20, cream);
    if (!levelMenu || !levelRiceLabel_ || !levelGrillLabel_ || !levelConfirmLabel_ || !levelBackLabel)
    {
        ok = false;
        return false;
    }
    auto* riceItem = MenuItemLabel::create(levelRiceLabel_, [this](Ref*) { selectLevel(nmk::LevelId::Rice); });
    auto* grillItem = MenuItemLabel::create(levelGrillLabel_, [this](Ref*) { selectLevel(nmk::LevelId::Grill); });
    auto* confirmItem = MenuItemLabel::create(levelConfirmLabel_, [this](Ref*) { confirmLevel(); });
    auto* levelBackItem = MenuItemLabel::create(levelBackLabel, [this](Ref*) { returnHome(); });
    riceItem->setPosition(480, 350);
    grillItem->setPosition(480, 290);
    confirmItem->setPosition(480, 220);
    levelBackItem->setPosition(480, 160);
    levelMenu->addChild(riceItem);
    levelMenu->addChild(grillItem);
    levelMenu->addChild(confirmItem);
    levelMenu->addChild(levelBackItem);
    levelMenu->setPosition(Vec2::ZERO);
    levelPage_->addChild(levelMenu);
    pageText(levelPage_, 480, 92, 15, gold, "1 / 2 选择   Enter 确认   Esc 返回");

    // 暂停和结果只遮住场景，R 重开时复用现有节点。
    curtain_->drawSolidRect({0,0},{visibleSize.width,visibleSize.height},{0.02f,0.06f,0.08f,0.72f});
    curtain_->drawSolidRect({262,190},{698,412},panel);
    curtain_->drawSolidRect({262,406},{698,412},{1.0f,0.67f,0.26f,1.0f});
    resultTitle_ = label(480,362,29,gold,"",9);
    resultText_ = label(480,291,19,cream,"",9);
    if (resultText_) resultText_->setAlignment(cocos2d::TextHAlignment::CENTER);

    pauseMenu_ = Menu::create();
    resultMenu_ = Menu::create();
    if (!pauseMenu_ || !resultMenu_)
    {
        ok = false;
        return false;
    }
    auto* resumeLabel = makeText("继续（P）", 24, cream);
    auto* pauseRestartLabel = makeText("重开（R）", 24, cream);
    auto* pauseHomeLabel = makeText("返回主页（M）", 24, cream);
    auto* resultRestartLabel = makeText("再来一局（R）", 24, cream);
    auto* resultHomeLabel = makeText("返回主页（M）", 24, cream);
    auto* resumeItem = MenuItemLabel::create(resumeLabel, [this](Ref*)
    {
        if (!round_.playing() && !round_.finished())
        {
            round_.togglePause();
            stopInput();
            refreshProgressBars();
        }
    });
    auto* pauseRestartItem = MenuItemLabel::create(pauseRestartLabel, [this](Ref*) { resetScene(); });
    auto* pauseHomeItem = MenuItemLabel::create(pauseHomeLabel, [this](Ref*) { returnHome(); });
    auto* resultRestartItem = MenuItemLabel::create(resultRestartLabel, [this](Ref*) { resetScene(); });
    auto* resultHomeItem = MenuItemLabel::create(resultHomeLabel, [this](Ref*) { returnHome(); });
    resumeItem->setPosition(320, 228);
    pauseRestartItem->setPosition(465, 228);
    pauseHomeItem->setPosition(610, 228);
    resultRestartItem->setPosition(380, 228);
    resultHomeItem->setPosition(600, 228);
    pauseMenu_->addChild(resumeItem);
    pauseMenu_->addChild(pauseRestartItem);
    pauseMenu_->addChild(pauseHomeItem);
    pauseMenu_->setPosition(Vec2::ZERO);
    resultMenu_->addChild(resultRestartItem);
    resultMenu_->addChild(resultHomeItem);
    resultMenu_->setPosition(Vec2::ZERO);
    pauseMenu_->setVisible(false);
    resultMenu_->setVisible(false);
    hudRoot_->addChild(pauseMenu_, 9);
    hudRoot_->addChild(resultMenu_, 9);
    return ok;
}

void GameScene::refreshProgressBars()
{
    const int seconds = round_.secondsLeft();
    char clockText[80];
    std::snprintf(clockText, sizeof(clockText), "%02d:%02d    得分 %d / %d",
                  seconds/60, seconds%60, orderBook_.score(), nmk::RoundState::targetScore);
    clockLabel_->setString(clockText);
    clockLabel_->setColor(seconds <= 15 ? gold : cream);

    // 两张订单卡只保留菜名、做法和剩余时间；分数在右上角统一显示。
    for (std::size_t i = 0; i < ordersHud_.size(); ++i)
    {
        if (i >= orderBook_.orderCount())
        {
            ordersHud_[i]->setString("等待新订单");
            recipesHud_[i]->setString("");
            timesHud_[i]->setString(std::to_string(static_cast<int>(std::ceil(refillIn_))) + " 秒后补单");
            timesHud_[i]->setColor(Color3B(91, 60, 47));
            continue;
        }
        const auto dish = orderBook_.orderDishAt(i);
        const float left = orderBook_.orderRemainingAt(i);
        ordersHud_[i]->setString(nmk::DishName(dish));
        recipesHud_[i]->setString(Directions(dish));
        timesHud_[i]->setString("剩余 " +
                               std::to_string(static_cast<int>(std::ceil(left))) + " 秒");
        timesHud_[i]->setColor(left < 10 ? Color3B(191, 68, 53) : Color3B(91, 60, 47));
    }

    // 加热位、砧板和水槽共用一个进度绘制节点；空位隐藏，读各自数据。
    if (progressDraw_)
    {
        progressDraw_->clear();
        const auto winSize = cocos2d::Director::getInstance()->getWinSize();

        // 把标签和进度条投影到对应工位前方，避免每帧重建节点。
        auto drawProgressTag = [&](cocos2d::Label* stateLabel,
                                   const cocos2d::Vec3& anchor,
                                   const std::string& name,
                                   const char* state,
                                   float progress,
                                   const Color4F& fill,
                                   const Color3B& textColor)
        {
            const cocos2d::Vec2 projected = worldCamera_ != nullptr
                ? worldCamera_->project(anchor)
                : cocos2d::Vec2(winSize.width * 0.5f, winSize.height * 0.5f);
            const float x = projected.x;
            const float y = winSize.height - projected.y;

            // 半透明底板保证进度条和状态文字在浅色地面上仍然清晰。
            RoundedRect(progressDraw_,
                        Rect(x - 31.0f, y - 36.0f, 62.0f, 40.0f),
                        6.0f, Color4F(0.05f, 0.04f, 0.06f, 0.72f));
            progressDraw_->drawSolidRect({x - 26.0f, y - 3.5f},
                                         {x + 26.0f, y + 3.5f}, barTrack);
            if (progress > 0.0f)
            {
                progressDraw_->drawSolidRect(
                    {x - 26.0f, y - 3.5f},
                    {x - 26.0f + 52.0f * progress, y + 3.5f}, fill);
            }

            if (stateLabel)
            {
                stateLabel->setString(name + "\n" + state);
                stateLabel->setColor(textColor);
                stateLabel->setPosition(x, y - 19.0f);
                stateLabel->setVisible(true);
            }
        };

        for (int i = 0; i < 2; ++i)
        {
            auto* stateLabel = wokProgressLabels_[i];
            const auto& wok = woks_[i];
            if (wok.IsEmpty())
            {
                if (stateLabel) stateLabel->setVisible(false);
                continue;
            }

            const bool burnt = wok.HasBurnt();
            const bool cooked = wok.AllCooked();
            const char* state = burnt ? "已焦/可清理" : cooked ? "可取" : "加热中";
            const float rawProgress = (burnt || cooked) ? 1.0f : wok.CookProgress();
            const float progress = std::max(0.0f, std::min(1.0f, rawProgress));
            const Color4F fill = burnt ? heatRed : cooked ? heatGreen : heatAmber;
            const Color3B textColor = burnt ? Color3B(255, 82, 61) :
                cooked ? mint : gold;
            if (stateLabel != nullptr)
            {
                // “已焦/可清理”比其余状态长，烧焦时缩一号字避免超出标签底板。
                const float fontSize = burnt ? 9.0f : 10.0f;
                stateLabel->setSystemFontSize(fontSize);
                stateLabel->setLineHeight(fontSize);
            }
            drawProgressTag(stateLabel,
                            {wokPositions_[i].x, 0.42f, wokPositions_[i].z + 0.52f},
                            std::to_string(i + 1) + nmk::HeaterSuffix(level_),
                            state, progress, fill, textColor);
        }

        // 砧板：按住 F 时增长，松开或走开只停推进，进度条保留。
        if (board_.IsEmpty())
        {
            if (boardProgressLabel_) boardProgressLabel_->setVisible(false);
        }
        else
        {
            const bool done = board_.IsCut();
            const float progress = std::max(0.0f, std::min(1.0f, board_.CutProgress()));
            drawProgressTag(boardProgressLabel_,
                            {boardX_, 0.42f, boardZ_ + 0.52f}, "砧板",
                            done ? "已切好" : "切配中", progress,
                            done ? heatGreen : heatAmber, done ? mint : gold);
        }

        // 水槽：先判断有没有盘，再按洗盘总时长换算比例。
        const nmk::PlateId sinkId = plateSystem_.sinkPlate();
        if (sinkId == nmk::kInvalidPlateId)
        {
            if (sinkProgressLabel_) sinkProgressLabel_->setVisible(false);
        }
        else
        {
            const float duration = plateSystem_.washDuration();
            const float rawProgress = duration > 0.0f
                ? plateSystem_.washProgress(sinkId) / duration : 0.0f;
            const float progress = std::max(0.0f, std::min(1.0f, rawProgress));
            const bool done = rawProgress >= 1.0f;
            drawProgressTag(sinkProgressLabel_,
                            {sinkX_, 0.42f, sinkZ_ + 0.52f}, "水槽",
                            done ? "已洗净" : "洗盘中", progress,
                            done ? heatGreen : heatAmber, done ? mint : gold);
        }
    }

    const bool atHome = inHome_;
    const bool atSettings = inSettings_;
    const bool atLevel = inLevelMenu_;
    const bool cover = atHome || atSettings || atLevel || !round_.playing();
    const bool showResult = !atHome && !atSettings && !atLevel && !round_.playing();
    curtain_->setVisible(cover);
    resultTitle_->setVisible(showResult);
    resultText_->setVisible(showResult);
    if (hudRoot_) hudRoot_->setVisible(!atHome && !atSettings && !atLevel);
    if (homePage_) homePage_->setVisible(atHome);
    if (settingsPage_) settingsPage_->setVisible(atSettings);
    if (levelPage_) levelPage_->setVisible(atLevel);
    if (pauseMenu_) pauseMenu_->setVisible(showResult && !round_.finished());
    if (resultMenu_) resultMenu_->setVisible(showResult && round_.finished());
    if (!cover) return;
    if (atHome)
    {
        if (homeStartLabel_) homeStartLabel_->setColor(homeFocus_ == 0 ? gold : cream);
        if (homeSettingsLabel_) homeSettingsLabel_->setColor(homeFocus_ == 1 ? gold : cream);
        if (homeExitLabel_) homeExitLabel_->setColor(homeFocus_ == 2 ? gold : cream);
        return;
    }
    if (atSettings)
    {
        if (settingsFullscreenLabel_)
            settingsFullscreenLabel_->setString(fullscreen_ ? "全屏：开" : "全屏：关");
        return;
    }
    if (atLevel)
    {
        if (levelRiceLabel_) levelRiceLabel_->setColor(pendingLevel_ == nmk::LevelId::Rice ? gold : cream);
        if (levelGrillLabel_) levelGrillLabel_->setColor(pendingLevel_ == nmk::LevelId::Grill ? gold : cream);
        if (levelConfirmLabel_) levelConfirmLabel_->setColor(tomato);
        return;
    }
    if (round_.finished())
    {
        const int score = orderBook_.score();
        resultTitle_->setString(score >= nmk::RoundState::targetScore ? "收摊了 · 达标" : "收摊了 · 未达标");
        resultText_->setString("完成 " + std::to_string(servedCount_) + " 单     得分 " +
            std::to_string(score) + " / " + std::to_string(nmk::RoundState::targetScore) +
            "");
    }
    else
    {
        resultTitle_->setString("暂停营业");
        resultText_->setString("订单和加工已暂停");
    }
}
