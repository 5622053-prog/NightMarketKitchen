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
const Color3B cream(255, 242, 213), mint(122, 229, 192), gold(255, 194, 102);
const Color4F green(0.25f, 0.82f, 0.63f, 1), amber(1, 0.67f, 0.26f, 1), red(1, 0.32f, 0.24f, 1);
const Color4F panel(0.14f, 0.23f, 0.26f, 0.98f);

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
    // === [本步新增：第五阶段] begin ===
    case DishId::GrilledPepper: return "青椒直接烤熟";
    case DishId::GrilledMushroom: return "香菇切好再烤";
    case DishId::PepperBeefSkewer: return "牛肉切好，与青椒同烤";
    case DishId::MushroomBeefSkewer: return "牛肉、香菇都切好再同烤";
    // === [本步新增：第五阶段] end ===
    default: return "";
    }
}

void Bar(DrawNode* draw, float x, float y, float width, float progress, Color4F color)
{
    const float ratio = std::max(0.0f, std::min(1.0f, progress));
    draw->drawSolidRect({x,y}, {x+width,y+4}, {0.08f,0.14f,0.16f,1});
    if (ratio > 0) draw->drawSolidRect({x,y}, {x+width*ratio,y+4}, color);
}
}

// 固定 960×640 设计坐标。上方三张订单，左右各一口锅，下方显示手持与反馈。
bool GameScene::buildHudVisuals(const cocos2d::Size& visibleSize)
{
    using namespace cocos2d;
    auto* background = DrawNode::create();
    progressDraw_ = DrawNode::create();
    curtain_ = DrawNode::create();
    if (!background || !progressDraw_ || !curtain_) return false;
    addChild(background, 2);
    addChild(progressDraw_, 3);
    addChild(curtain_, 8);

    bool ok = true;
    auto label = [this, &ok](float x, float y, float size, Color3B color,
                             const char* text = "", int layer = 4)
    {
        auto* node = Label::createWithSystemFont(text, "Microsoft YaHei", size);
        if (!node) { ok = false; return node; }
        node->setPosition(x, y);
        node->setColor(color);
        addChild(node, layer);
        return node;
    };

    for (int i = 0; i < 3; ++i)
    {
        const float x = 112.0f + i*216;
        background->drawSolidRect({x-104,546}, {x+104,632}, panel);
        ordersHud_[i] = label(x,613,18,cream);
        recipesHud_[i] = label(x,591,14,cream);
        timesHud_[i] = label(x,570,14,mint);
    }
    background->drawSolidRect({656,546},{952,632},panel);
    levelLabel_ = label(804,616,15,gold);
    clockLabel_ = label(804,589,22,cream);
    topHudLabel_ = label(804,562,14,mint);

    for (int i = 0; i < 2; ++i)
    {
        const float x = i == 0 ? 60.0f : 900.0f;
        background->drawSolidRect({x-53,298},{x+53,448},panel);
        wokBarLabels_[i] = label(x,431,15,gold);
        for (int j = 0; j < 3; ++j)
            partsHud_[i*3+j] = label(x,398-j*37.0f,14,cream);
        background->drawSolidRect({x-53,219},{x+53,279},panel);
    }
    boardLabel_ = label(60,258,14,cream);
    sinkBarLabel_ = label(900,258,14,cream);

    background->drawSolidRect({0,0},{960,64},panel);
    label(77,42,14,cream,"WASD  移动");
    label(77,18,14,mint,"E  取放 / 交单");
    label(884,42,14,cream,"按住 F  切 / 洗");
    label(884,18,14,mint,"P  暂停   R  重开");
    bottomStatusLabel_ = label(480,43,16,cream);
    feedbackLabel_ = label(480,18,15,gold);

    // 暂停和结果只遮住场景，R 重开时复用现有节点。
    curtain_->drawSolidRect({0,0},{visibleSize.width,visibleSize.height},{0.02f,0.06f,0.08f,0.72f});
    curtain_->drawSolidRect({262,228},{698,412},panel);
    curtain_->drawSolidRect({262,406},{698,412},amber);
    resultTitle_ = label(480,362,29,gold,"",9);
    resultText_ = label(480,291,19,cream,"",9);
    if (resultText_) resultText_->setAlignment(cocos2d::TextHAlignment::CENTER);
    return ok;
}

void GameScene::refreshProgressBars()
{
    progressDraw_->clear();
    const int seconds = round_.secondsLeft();
    char clockText[80];
    std::snprintf(clockText, sizeof(clockText), "%02d:%02d     %d / %d 分",
                  seconds/60, seconds%60, orderBook_.score(), nmk::RoundState::targetScore);
    clockLabel_->setString(clockText);
    clockLabel_->setColor(seconds <= 15 ? gold : cream);

    // 每张票都读取自己的剩余时间。超时删除后按创建顺序向前补位。
    for (std::size_t i = 0; i < ordersHud_.size(); ++i)
    {
        if (i >= orderBook_.orderCount())
        {
            ordersHud_[i]->setString("等待新订单");
            recipesHud_[i]->setString("");
            timesHud_[i]->setString(std::to_string(static_cast<int>(std::ceil(refillIn_))) + " 秒后补单");
            continue;
        }
        const auto dish = orderBook_.orderDishAt(i);
        const float left = orderBook_.orderRemainingAt(i);
        const auto points = std::to_string(nmk::ScoreForDish(dish));
        ordersHud_[i]->setString("#" + std::to_string(orderBook_.orderIdAt(i)) + "   " + nmk::DishName(dish));
        recipesHud_[i]->setString(Directions(dish));
        timesHud_[i]->setString(points + " 分    /    " +
                               std::to_string(static_cast<int>(std::ceil(left))) + " 秒");
        Bar(progressDraw_, 19.0f + i*216, 553, 186, left/orderBook_.orderTimeLimitAt(i),
            left < 10 ? red : green);
    }

    // 每份原料单独绘制。加热时黄条增长，熟后绿条消退，焦后变红。
    for (int i = 0; i < 2; ++i)
    {
        const auto& wok = woks_[i];
        const auto* food = wok.Peek();
        // === [本步新增：第五阶段] begin ===
        const char* heating = level_ == nmk::LevelId::Grill ? "烤制" : "炒制";
        const char* state = wok.IsEmpty() ? "空" : wok.HasBurnt() ? "焦" :
                            wok.AllCooked() ? "全熟" : heating;
        wokBarLabels_[i]->setString(std::to_string(i+1) + nmk::HeaterSuffix(level_) + "  " + state);
        // === [本步新增：第五阶段] end ===
        for (int j = 0; j < 3; ++j)
        {
            auto* label = partsHud_[3*i+j];
            if (!food || j >= food->count)
            {
                label->setString("");
                continue;
            }
            const auto& p = food->parts[j];
            const auto rule = nmk::RuleOf(p.id);
            const bool burnt = p.cook == nmk::CookState::Burnt;
            const bool cooked = p.cook == nmk::CookState::Cooked;
            const float safety = (rule.burnSeconds-p.heatSeconds)/(rule.burnSeconds-rule.cookSeconds);
            // 成熟后显示离烧焦还有几秒，优先取出最危险的一锅。
            std::string status = std::string("  ") + (burnt ? "焦" : heating);
            if (cooked)
                status = " 熟 " + std::to_string(static_cast<int>(std::ceil(rule.burnSeconds-p.heatSeconds))) + "s";
            label->setString(nmk::PieceName(p) + status);
            Bar(progressDraw_, i == 0 ? 18.0f : 858.0f, 380.0f-j*37, 84,
                burnt ? 1 : cooked ? safety : wok.CookProgress(j), burnt ? red : cooked ? green : amber);
        }
    }

    const auto sink = plateSystem_.sinkPlate();
    const float wash = sink == nmk::kInvalidPlateId ? 0.0f :
                       plateSystem_.washProgress(sink) / plateSystem_.washDuration();
    sinkBarLabel_->setString(sink == nmk::kInvalidPlateId ? "水槽  空" : wash >= 1 ? "洗净  E 取" : "洗盘  按 F");
    boardLabel_->setString(board_.IsEmpty() ? "砧板  空" : board_.IsCut() ? "切好  E 取" : "切丁  按 F");
    Bar(progressDraw_, 18, 234, 84, board_.CutProgress(), green);
    Bar(progressDraw_, 858, 234, 84, wash, green);

    const bool cover = inLevelMenu_ || !round_.playing();
    curtain_->setVisible(cover);
    resultTitle_->setVisible(cover);
    resultText_->setVisible(cover);
    if (!cover) return;
    // === [本步新增：第五阶段] begin ===
    if (inLevelMenu_)
    {
        resultTitle_->setString("夜市厨房 · 选择关卡");
        resultText_->setString("1  街口炒饭摊      2  巷尾炭烤摊\n\n按数字键开局");
        return;
    }
    // === [本步新增：第五阶段] end ===
    if (round_.finished())
    {
        const int score = orderBook_.score();
        resultTitle_->setString(score >= nmk::RoundState::targetScore ? "收摊了 · 达标" : "收摊了 · 未达标");
        resultText_->setString("完成 " + std::to_string(servedCount_) + " 单     得分 " +
            std::to_string(score) + " / " + std::to_string(nmk::RoundState::targetScore) +
            "\n\nR  再来一局      M  返回选关");
    }
    else
    {
        resultTitle_->setString("暂停营业");
        resultText_->setString("订单和加工已暂停\n\nP  继续    R  重开    M  返回选关");
    }
}
