// === [本步新增：A与B/C对接的中文讲解注释] begin ===
// 【实际运行路线】本轮只添加教学注释，不改变游戏代码的执行逻辑。
// ① AppDelegate.cpp 调用 GameScene::create()，Cocos 在创建场景时调用本文件的 init()。
// ② init() 准备数据、画面和按键回调；scheduleUpdate() 让引擎以后每帧调用 update(dt)。
// ③ 按 WASD → setMoveKey() 记录按键状态 → update() 计算移动，并通过 canMoveTo() 检查碰撞。
// ④ update() 用 findTargetStation() 选择靠近且面向的工位，updateHighlight() 画出黄色框。
// ⑤ 按 E → handleInteract() → 根据工位调用取蛋、拿盘或桌面取放函数。
// ⑥ A 调用 B/C 的规则函数 → 检查成功/失败 → 更新手持与位置数据 → refreshVisuals() 更新画面。
// 建议先追踪取蛋这条线：init → 按 E 的回调 → handleInteract → interactWithEggCrate → refreshVisuals。
// 再看 interactWithEmptyTable（B 的食材桌面）和 interactWithPlateRack（C 的盘子筛选）。
// 函数写在文件下方也能被调用；调用结束后会返回调用处，继续执行后面的语句。
// 语法速查：GameScene::函数名 表示定义这个类的成员函数；nmk::类型/函数 表示团队命名空间中的名字。
// 对象.方法() 直接访问对象；指针->方法() 通过指针访问对象；= 是赋值，== 是比较，!= 是不等于。
// const 局部变量初始化后不能重新赋值；void 函数不返回值；bool 函数用 true/false 表示判断结果。
// nmk::ToString(result) 是团队提供的“结果枚举转文字”函数，std::to_string(数字) 是标准库的“数字转文字”。

#include "World/GameScene.h" // 引入 A 场景的类声明；#include 是编译时展开，不是运行时调用
#include "Gameplay/FoodSelfCheck.h" // B 的食材自检函数声明
#include "Gameplay/FoodTypes.h" // B 的 Item、FoodResult 等物品类型和结果枚举
#include "Gameplay/PickupSelfCheck.h" // B 的取放自检函数声明
#include <algorithm> // C++ 标准库：本文件使用 std::min/std::max 夹住坐标
#include <cmath> // C++ 数学库头文件；保留现有包含，本轮不修改逻辑
#include <limits> // C++ 数值范围工具，选最近工位时用到最大的 float
#include "Plates/PlateSelfCheck.h" // C 的餐盘自检函数声明
#include "Plates/PlateSystem.h" // C 的 PlateSystem、PlateId 和 PlateResult
#include <string> // C++ 字符串 std::string 和数字转文字 std::to_string


// 【1 开局】由 Cocos 创建场景时调用。先初始化，再登记事件；本函数不会每帧执行。
bool GameScene::init()
{
    if (!cocos2d::Scene::init()) // 先调用基类的初始化；! 表示取反，因此失败时进入分支
    {
        return false; // 初始化失败，把 false 返回 Cocos，不继续创建这个场景
    }

    const bool foodOk = nmk::RunFoodSelfCheck(); // 运行 B 的食材自检，把成功/失败保存在局部只读布尔变量中
    const bool platesOk = nmk::RunPlateSelfCheck(); // 运行 C 的餐盘自检；自检使用自己的测试对象，不给玩家发盘
    const bool pickupOk = nmk::RunPickupSelfCheck(); // 运行 B 的取放自检，检查桌面/鸡蛋箱等规则
    CCLOG("Stage 2 - food: %s, plates: %s, pickup: %s", // Cocos 日志；三个 %s 分别由后面三个字符串填入
          foodOk ? "PASS" : "FAIL", // 条件 ? 真时的值 : 假时的值；把食材自检结果转为文字
          platesOk ? "PASS" : "FAIL", // 把餐盘自检结果转为文字
          pickupOk ? "PASS" : "FAIL"); // 把取放自检结果转为文字，并结束 CCLOG 调用

    std::string text = "Night Market - A (Stage 2)"; // 准备标题字符串；这是局部变量，不是持久的场景成员
    text += foodOk ? "\nFood: PASS" : "\nFood: FAIL"; // += 把结果文字接到末尾；\n 表示换行
    text += platesOk ? " | Plate: PASS" : " | Plate: FAIL"; // 接上餐盘自检结果
    text += pickupOk ? " | Pickup: PASS" : " | Pickup: FAIL"; // 接上取放自检结果

    auto title = cocos2d::Label::createWithSystemFont( // Cocos 创建文字节点；auto 让编译器推导返回的指针类型
        text, "Arial", 18); // 文字内容、系统字体名、字号 18，都是上一行函数的实参
    if (title == nullptr) // 创建失败则没有有效节点，不能继续调用它的方法
    {
        return false; // 初始化失败，把 false 返回 Cocos，不继续创建这个场景
    }

    const auto size = cocos2d::Director::getInstance()->getVisibleSize(); // 向 Cocos 管理器查询可见区域宽高；-> 通过指针访问方法
    const auto origin = cocos2d::Director::getInstance()->getVisibleOrigin(); // 查询可见区域原点，后面的布局以它作为偏移
    title->setPosition(origin.x + size.width / 2, // 把标题放在水平方向的中间；第一个实参是 x 坐标
                       origin.y + size.height - 36.0f); // 标题的 y 坐标，距离可见区域顶部 36
    addChild(title, 3); // 把标题加入当前场景；绘制层级 3，高于本场景的地板/角色

    floorRect_ = cocos2d::Rect(origin.x + 60.0f, // 定义地板矩形；Rect 的四个参数依次是左下角 x、y、宽、高
                               origin.y + 72.0f, // 地板左下角 y
                               size.width - 120.0f, // 地板宽度，左右各留出 60
                               size.height - 144.0f); // 地板高度，上下各留出 72

    auto sceneMap = cocos2d::DrawNode::create(); // 创建画地板、墙和台子的绘图节点
    if (sceneMap == nullptr) // 如果创建失败，退出初始化
    {
        return false; // 初始化失败，把 false 返回 Cocos，不继续创建这个场景
    }

    const cocos2d::Vec2 floorMin(floorRect_.getMinX(), floorRect_.getMinY()); // 用地板左下角构造二维坐标；Vec2 来自 Cocos
    const cocos2d::Vec2 floorMax(floorRect_.getMaxX(), floorRect_.getMaxY()); // 用地板右上角构造二维坐标
    sceneMap->drawSolidRect(floorMin, floorMax, // 用两个对角点画实心地板；颜色在下一行
                            cocos2d::Color4F(0.18f, 0.17f, 0.16f, 1.0f)); // RGBA 浮点颜色，前三项为红绿蓝，最后一项 1 表示不透明
    sceneMap->drawRect(floorMin, floorMax, // 为地板画轮廓线
                       cocos2d::Color4F(0.48f, 0.44f, 0.38f, 1.0f)); // 地板轮廓的颜色

    obstacles_.clear(); // 清空碰撞矩形数组，随后重新登记墙和所有工位
    const cocos2d::Rect wallRect(origin.x + 140.0f, origin.y + 420.0f, 180.0f, 36.0f); // 这堵墙的左下角位置和宽高
    obstacles_.push_back(wallRect); // push_back 将墙矩形加入障碍数组，让 canMoveTo() 检查它

    sceneMap->drawSolidRect( // 开始绘制墙的实心矩形，下面依次提供两个对角点和颜色
        cocos2d::Vec2(wallRect.getMinX(), wallRect.getMinY()), // 墙的左下角
        cocos2d::Vec2(wallRect.getMaxX(), wallRect.getMaxY()), // 墙的右上角
        cocos2d::Color4F(0.42f, 0.42f, 0.46f, 1.0f)); // 墙的填充色
    sceneMap->drawRect( // 开始绘制墙的轮廓
        cocos2d::Vec2(wallRect.getMinX(), wallRect.getMinY()), // 墙的左下角
        cocos2d::Vec2(wallRect.getMaxX(), wallRect.getMaxY()), // 墙的右上角
        cocos2d::Color4F(0.65f, 0.65f, 0.70f, 1.0f)); // 墙的轮廓色

    auto wallLabel = cocos2d::Label::createWithSystemFont("Wall", "Arial", 16); // 创建墙的说明文字
    if (wallLabel != nullptr) // 节点存在才设置位置和加入场景；!= 表示不等于
    {
        wallLabel->setPosition(wallRect.getMidX(), wallRect.getMidY()); // 放在墙矩形的中心
        addChild(wallLabel, 1); // 将墙说明文字加入场景
    }

    // 【1.1 数据开局】A 建立 B 的桌面对象、重置 C 的餐盘系统，并清空自己的手持和位置记录。
    stations_.clear(); // 清空工位数组，下面重新登记鸡蛋箱、两张桌和盘架
    emptyTables_.assign(2, nmk::EmptyTable{}); // A→B：assign(数量,初值)，建立两张没有食物的桌面；{} 默认构造对象
    tablePlateIds_.assign(2, nmk::kInvalidPlateId); // A：两张桌上的盘号起初都无效，表示没有盘子
    tableItemLabels_.clear(); // 清空“每张桌子的文字节点”数组，后面创建时再填入
    plateSystem_.reset(); // A→C：把餐盘系统恢复开局状态
    plateLocations_.assign(plateSystem_.plateCount(), PlateLocation::OnRack); // A 向 C 查询总盘数，再把每只盘子的位置记录为盘架
    handKind_ = HandKind::None; // A：手持类别改为空手；具体物品数据须在相关语句中同步清理
    heldFood_ = nmk::Item{}; // A：把手中的食物设为空；放桌时只在 B 确认成功后清手，避免丢失物品
    heldPlateId_ = nmk::kInvalidPlateId; // A：手中不再记录任何盘子编号

    // 【1.2 工位布局】这些 Station 只描述位置/类型；食材和盘子的真实数据在上面的对象中。
    const Station eggStation{ // 用花括号按 Station 的成员声明顺序初始化鸡蛋箱工位
        StationKind::EggCrate, // 工位类型：鸡蛋箱；StationKind:: 表示取该枚举中的选项
        cocos2d::Rect(origin.x + 150.0f, origin.y + 220.0f, 84.0f, 84.0f), // 鸡蛋箱的矩形区域，大小 84×84
        -1, // 非桌面工位，没有对应的 emptyTables_ 下标
        "Egg Crate" // 鸡蛋箱显示名字
    };
    const Station table1Station{ // 初始化第一张桌子的工位数据
        StationKind::EmptyTable, // 工位类型：桌面
        cocos2d::Rect(origin.x + 400.0f, origin.y + 370.0f, 84.0f, 84.0f), // 第一张桌子的矩形区域
        0, // 对应 emptyTables_[0] 和 tablePlateIds_[0]，数组下标从 0 开始
        "Table 1" // 玩家看到的桌名为 Table 1，下标仍为 0
    };
    const Station table2Station{ // 初始化第二张桌子的工位数据
        StationKind::EmptyTable, // 工位类型：桌面
        cocos2d::Rect(origin.x + 500.0f, origin.y + 370.0f, 84.0f, 84.0f), // 第二张桌子的矩形区域
        1, // 对应下标 1，也就是第二张桌子
        "Table 2" // 第二张桌子的显示名字
    };
    const Station rackStation{ // 初始化盘架工位数据；它不直接保存盘子内容，盘号位置另行记录
        StationKind::PlateRack, // 工位类型：盘架
        cocos2d::Rect(origin.x + 720.0f, origin.y + 220.0f, 84.0f, 84.0f), // 盘架的矩形区域
        -1, // 非桌面工位，没有对应的 emptyTables_ 下标
        "Plate Rack" // 盘架显示名字
    };

    stations_.push_back(eggStation); // 加入工位数组，此处成为工位下标 0
    stations_.push_back(table1Station); // 成为工位下标 1，但其 tableIndex 为 0；两种编号不要混淆
    stations_.push_back(table2Station); // 成为工位下标 2，其 tableIndex 为 1
    stations_.push_back(rackStation); // 成为工位下标 3

    // 【工位遍历】初始化时画工位；refreshVisuals 中则读取工位位置来画桌面物品。
    for (const auto &station : stations_) // 范围 for 逐个读取工位；auto 推导类型，& 避免复制，const 禁止通过它修改
    {
        obstacles_.push_back(station.rect); // 把每个工位也加入碰撞障碍，角色不能穿过它

        cocos2d::Color4F fillColor(0.72f, 0.49f, 0.26f, 1.0f); // 工位默认填充色：棕色桌面
        cocos2d::Color4F borderColor(0.90f, 0.72f, 0.48f, 1.0f); // 工位默认边框色
        if (station.kind == StationKind::EggCrate) // 如果是鸡蛋箱，用下面的颜色区分
        {
            fillColor = cocos2d::Color4F(0.76f, 0.64f, 0.22f, 1.0f); // 鸡蛋箱填充色
            borderColor = cocos2d::Color4F(0.96f, 0.86f, 0.42f, 1.0f); // 鸡蛋箱边框色
        }
        else if (station.kind == StationKind::PlateRack) // 否则若是盘架，使用蓝色；else if 只在之前分支未命中时判断
        {
            fillColor = cocos2d::Color4F(0.28f, 0.50f, 0.68f, 1.0f); // 盘架填充色
            borderColor = cocos2d::Color4F(0.54f, 0.78f, 0.96f, 1.0f); // 盘架边框色
        }

        const cocos2d::Vec2 sMin(station.rect.getMinX(), station.rect.getMinY()); // 当前工位左下角
        const cocos2d::Vec2 sMax(station.rect.getMaxX(), station.rect.getMaxY()); // 当前工位右上角
        sceneMap->drawSolidRect(sMin, sMax, fillColor); // 画出工位的实心矩形
        sceneMap->drawRect(sMin, sMax, borderColor); // 画出工位的边框

        auto nameLabel = cocos2d::Label::createWithSystemFont(station.label, "Arial", 14); // 用工位名字创建文字节点
        if (nameLabel != nullptr) // 节点创建成功才操作它
        {
            nameLabel->setPosition(station.rect.getMidX(), station.rect.getMaxY() - 14.0f); // 名字放在工位上部居中
            addChild(nameLabel, 2); // 将工位名字加入当前场景，层级为 2
        }

        if (station.kind == StationKind::EmptyTable) // 每张桌子需要额外的“桌上有什么”文字
        {
            auto itemLabel = cocos2d::Label::createWithSystemFont("Empty", "Arial", 13); // 桌面初始显示 Empty，之后由 refreshVisuals() 更新
            if (itemLabel != nullptr) // 桌面文字节点创建成功
            {
                itemLabel->setPosition(station.rect.getMidX(), station.rect.getMinY() + 24.0f); // 放在桌子下部居中
                addChild(itemLabel, 2); // 加入场景才能显示
                tableItemLabels_.push_back(itemLabel); // 保存文字节点指针，后面按桌号更新文字
            }
        }
        else if (station.kind == StationKind::PlateRack) // 否则若是盘架，使用蓝色；else if 只在之前分支未命中时判断
        {
            rackLabel_ = cocos2d::Label::createWithSystemFont("", "Arial", 12); // 创建盘架剩余盘号的文字，先留空
            if (rackLabel_ != nullptr) // 盘架文字节点存在才进行设置或刷新
            {
                rackLabel_->setPosition(station.rect.getMidX(), station.rect.getMinY() + 24.0f); // 设置盘架文字位置
                addChild(rackLabel_, 2); // 将盘架文字加入场景
            }
        }
    }

    addChild(sceneMap, 0); // 地图放在绘制层级 0，位于角色和界面后方

    // 【1.3 显示节点】地图、角色、朝向、高亮和物品分层；更新局部显示时不必重建整个场景。
    highlightNode_ = cocos2d::DrawNode::create(); // 创建专用高亮绘图层，避免清高亮时擦掉地图
    if (highlightNode_ == nullptr) // 高亮层创建失败则初始化失败
    {
        return false; // 初始化失败，把 false 返回 Cocos，不继续创建这个场景
    }
    addChild(highlightNode_, 2); // 高亮框绘制层级 2

    itemsNode_ = cocos2d::DrawNode::create(); // 创建专用桌面物品绘图层，物品刷新时可单独清空重画
    if (itemsNode_ == nullptr) // 物品层创建失败则初始化失败
    {
        return false; // 初始化失败，把 false 返回 Cocos，不继续创建这个场景
    }
    addChild(itemsNode_, 2); // 物品绘制层级 2

    player_ = cocos2d::DrawNode::create(); // 给头文件中的成员 player_ 赋值，不能另写 auto player_ 遮住这个成员
    if (player_ == nullptr) // 角色节点创建失败则停止初始化
    {
        return false; // 初始化失败，把 false 返回 Cocos，不继续创建这个场景
    }

    player_->drawSolidRect( // 在角色自身的局部坐标中画绿色方块
        cocos2d::Vec2(-kPlayerHalfSize, -kPlayerHalfSize), // 角色方块的局部左下角 (-18,-18)
        cocos2d::Vec2(kPlayerHalfSize, kPlayerHalfSize), // 角色方块的局部右上角 (18,18)
        cocos2d::Color4F::GREEN); // 使用 Cocos 预定义绿色
    player_->setPosition(origin.x + 492.0f, // 设置角色在场景中的初始 x 坐标
                         origin.y + 160.0f); // 设置角色初始 y 坐标；与角色内部绘图用的局部坐标不同
    addChild(player_, 1); // 将角色加入场景；角色层级 1

    facingMarker_ = cocos2d::DrawNode::create(); // 创建朝向小方块
    if (facingMarker_ == nullptr) // 朝向节点创建失败则停止初始化
    {
        return false; // 初始化失败，把 false 返回 Cocos，不继续创建这个场景
    }
    facingMarker_->drawSolidRect( // 在朝向节点内部画黄色小方块
        cocos2d::Vec2(-5.0f, -5.0f), // 黄色块的左下角
        cocos2d::Vec2(5.0f, 5.0f), // 黄色块的右上角，整体大小 10×10
        cocos2d::Color4F::YELLOW); // 使用 Cocos 预定义黄色
    facingMarker_->setPosition(facing_ * (kPlayerHalfSize - 4.0f)); // 用朝向向量乘距离，将黄色块放在角色朝向的一侧
    player_->addChild(facingMarker_, 1); // 把黄色块挂在角色下面，角色移动时它会跟随

    handItemLabel_ = cocos2d::Label::createWithSystemFont("", "Arial", 12); // 创建角色头顶的物品说明文字
    if (handItemLabel_ != nullptr) // 手持文字存在才调用其方法
    {
        handItemLabel_->setPosition(0.0f, kPlayerHalfSize + 12.0f); // 相对于角色中心，向上移到角色头顶
        player_->addChild(handItemLabel_, 2); // 作为角色子节点，文字会随角色移动
    }

    handStatusLabel_ = cocos2d::Label::createWithSystemFont("", "Arial", 16); // 创建底部的手持和目标状态文字
    if (handStatusLabel_ != nullptr) // 底部状态文字存在才操作
    {
        handStatusLabel_->setPosition(origin.x + size.width / 2, origin.y + 44.0f); // 底部状态文字放在水平中间、距底部 44 的位置
        addChild(handStatusLabel_, 3); // 界面层级 3，显示在地图和角色上方
    }

    feedbackLabel_ = cocos2d::Label::createWithSystemFont("", "Arial", 15); // 创建最近一次操作成功/失败的反馈文字
    if (feedbackLabel_ != nullptr) // 反馈文字存在才设置或更新
    {
        feedbackLabel_->setColor(cocos2d::Color3B(255, 230, 120)); // 文字 RGB 颜色用 0~255 的整数；不同于 Color4F 的 0~1 浮点颜色
        feedbackLabel_->setPosition(origin.x + size.width / 2, origin.y + 18.0f); // 反馈文字放在底部更靠下的位置
        addChild(feedbackLabel_, 3); // 加入界面层
    }

    // 【1.4 登记事件】这里保存按键后要执行的函数；并不是 init() 当场执行取蛋/拿盘。
    auto keyboard = cocos2d::EventListenerKeyboard::create(); // 创建 Cocos 键盘监听器；它负责接收按下和松开事件
    if (keyboard == nullptr) // 监听器创建失败就不能完成本次初始化
    {
        return false; // 初始化失败，把 false 返回 Cocos，不继续创建这个场景
    }

    // 【按下】lambda 匿名函数：[this] 捕获场景指针；后面的花括号是事件到来时执行的函数体。
    keyboard->onKeyPressed = [this](cocos2d::EventKeyboard::KeyCode key, cocos2d::Event*) // 登记按下回调；[this] 允许访问当前场景成员；key 是按键编号；未命名 Event* 参数本次不用
    {
        setMoveKey(key, true); // 告诉移动状态函数这个键已按下；按 E 时它不会修改任何 WASD 状态
        if (key == cocos2d::EventKeyboard::KeyCode::KEY_E && !interactKeyDown_) // && 为并且，! 为取反：按的是 E 且此前尚未按住 E，才执行一次交互
        {
            interactKeyDown_ = true; // 先记住 E 已按住，过滤系统产生的长按重复按键事件
            handleInteract(); // 进入交互入口 7；这个调用结束后回到这里，按键回调随后结束
        }
    };

    // 【松开】清移动状态，并解除 E 防连发；下一次按 E 才能再次操作。
    keyboard->onKeyReleased = [this](cocos2d::EventKeyboard::KeyCode key, cocos2d::Event*) // 登记松开回调，Cocos 收到松键事件时才执行花括号内代码
    {
        setMoveKey(key, false); // 清除对应 WASD 的按住状态
        if (key == cocos2d::EventKeyboard::KeyCode::KEY_E) // 松开的是 E 时，解除交互防连发标记
        {
            interactKeyDown_ = false; // 允许下一次重新按 E 时触发交互
        }
    };

    getEventDispatcher()->addEventListenerWithSceneGraphPriority(keyboard, this); // 把监听器注册给 Cocos，并与当前场景节点关联，按键回调才会生效
    scheduleUpdate(); // 登记每帧更新；不是现在手动执行 update，而是让引擎以后每帧调用它

    selectedStationIndex_ = findTargetStation(); // 按当前玩家位置和朝向重新找目标；结果是工位下标或 -1
    updateHighlight(); // 根据目标编号更新黄色高亮框，进入函数 5 后再返回
    refreshVisuals(); // 根据最新数据更新画面，进入函数 11 后再返回；不会凭空产生物品
    return true; // 初始化完成，把成功结果返回 Cocos；之后等待事件和每帧更新
}


// 【2 按键记录】由按下/松开回调调用；只更新方向状态，真正的位置变化在 update()。
void GameScene::setMoveKey(cocos2d::EventKeyboard::KeyCode key, bool isPressed)
{
    if (key == cocos2d::EventKeyboard::KeyCode::KEY_D) // 收到 D 键就处理向右状态
    {
        moveRight_ = isPressed; // 按下时 true，松开时 false；赋值只记状态，不直接移动
    }
    else if (key == cocos2d::EventKeyboard::KeyCode::KEY_A) // 收到 A 键就处理向左状态
    {
        moveLeft_ = isPressed; // 记录向左是否按住
    }
    else if (key == cocos2d::EventKeyboard::KeyCode::KEY_W) // 收到 W 键就处理向上状态
    {
        moveUp_ = isPressed; // 记录向上是否按住
    }
    else if (key == cocos2d::EventKeyboard::KeyCode::KEY_S) // 收到 S 键就处理向下状态
    {
        moveDown_ = isPressed; // 记录向下是否按住；其他键不进入这四个分支
    }
}


// 【3 移动检查】由 update() 调用，拿候选中心坐标构造碰撞盒；通过返回 true，否则 false。
bool GameScene::canMoveTo(float centerX, float centerY) const
{
    const cocos2d::Rect playerBox( // 在候选位置建立角色的轴对齐矩形碰撞盒
        centerX - kPlayerHalfSize, // 中心 x 减半宽得到左下角 x
        centerY - kPlayerHalfSize, // 中心 y 减半高得到左下角 y
        kPlayerHalfSize * 2.0f, // 完整宽度 36
        kPlayerHalfSize * 2.0f); // 完整高度 36

    if (playerBox.getMinX() < floorRect_.getMinX() || // || 表示或者；角色左边超出地板，或下面任意一边越界，都不能走
        playerBox.getMaxX() > floorRect_.getMaxX() || // 检查右边是否超出
        playerBox.getMinY() < floorRect_.getMinY() || // 检查下边是否超出
        playerBox.getMaxY() > floorRect_.getMaxY()) // 检查上边是否超出
    {
        return false; // 候选位置越界或撞到障碍，返回 false，调用处不执行该方向移动
    }

    for (const auto &obstacle : obstacles_) // 逐个读取墙/工位的障碍矩形，不复制原矩形
    {
        if (playerBox.intersectsRect(obstacle)) // Cocos 判断两个矩形是否相交；相交说明候选位置撞到障碍
        {
            return false; // 候选位置越界或撞到障碍，返回 false，调用处不执行该方向移动
        }
    }

    return true; // 既没有越出地板也没有撞障碍，返回 true，调用处可以执行该方向移动
}


// 【4 目标选择】由 update()、init() 和按 E 时调用；结果是 stations_ 的一个下标或 -1。
int GameScene::findTargetStation() const
{
    const cocos2d::Vec2 playerPos = player_->getPosition(); // 读取角色当前中心位置，后面的范围和朝向都以它为基准
    const float reachPadding = 26.0f; // 角色碰撞盒外，再扩展 26 作为交互距离
    const cocos2d::Rect reachBox( // 建立比角色大的交互矩形；先筛选附近工位
        playerPos.x - (kPlayerHalfSize + reachPadding), // 交互矩形左下角 x
        playerPos.y - (kPlayerHalfSize + reachPadding), // 交互矩形左下角 y
        (kPlayerHalfSize + reachPadding) * 2.0f, // 交互矩形宽度
        (kPlayerHalfSize + reachPadding) * 2.0f); // 交互矩形高度

    const cocos2d::Vec2 probePos = playerPos + facing_ * (kPlayerHalfSize + 18.0f); // 在角色前方取一个参考点，用它挑选更靠前、更接近的工位

    int bestIndex = -1; // 默认没有目标，找到候选后才改成有效下标
    float bestDistSq = std::numeric_limits<float>::max(); // 最近距离的初值设为 float 最大值，保证第一个合法候选能被选中

    for (int i = 0; i < static_cast<int>(stations_.size()); ++i) // 逐个检查工位；static_cast 显式转换类型，++i 使下标增加 1
    {
        const cocos2d::Rect &rect = stations_[i].rect; // & 是引用，rect 是这个工位矩形的只读别名，不额外复制
        if (!reachBox.intersectsRect(rect)) // 工位不在交互范围内就跳过
        {
            continue; // 跳过当前工位，继续检查 for 循环中的下一个工位
        }

        cocos2d::Vec2 toStation(rect.getMidX() - playerPos.x, // 用目标中心减角色位置得到“指向工位”的向量，先算 x
                                rect.getMidY() - playerPos.y); // 再算指向工位的 y 分量
        if (toStation.lengthSquared() > 1e-4f) // 向量长度平方大于 0.0001 才归一化，避免接近零向量时无意义地除长度
        {
            toStation.normalize(); // 把向量长度变成 1，只保留方向
        }
        if (facing_.dot(toStation) < 0.25f) // 单位向量点积衡量朝向一致程度；低于阈值说明工位不够靠前，跳过
        {
            continue; // 跳过当前工位，继续检查 for 循环中的下一个工位
        }

        const float clampedX = std::max(rect.getMinX(), std::min(probePos.x, rect.getMaxX())); // 将参考点 x 限制在矩形左右边界之间，得到矩形上最近点的 x
        const float clampedY = std::max(rect.getMinY(), std::min(probePos.y, rect.getMaxY())); // 同理得到最近点的 y；max/min 来自 C++ 标准库
        const float dx = probePos.x - clampedX; // 参考点到矩形最近点的水平差
        const float dy = probePos.y - clampedY; // 垂直差
        const float distSq = dx * dx + dy * dy; // 距离平方；只比较远近，不必开平方

        if (distSq < bestDistSq) // 当前工位比之前选中的更接近参考点
        {
            bestDistSq = distSq; // 更新最小距离平方
            bestIndex = i; // 记住对应工位下标，最终只返回一个目标
        }
    }

    return bestIndex; // 把目标下标返回调用处；没有合法候选就仍是 -1
}


// 【5 目标显示】把 findTargetStation() 的选择画成黄色边框；不进行物品取放。
void GameScene::updateHighlight()
{
    highlightNode_->clear(); // 清掉上一次的黄色框，只影响高亮层，不清地图
    if (selectedStationIndex_ < 0 || selectedStationIndex_ >= static_cast<int>(stations_.size())) // 先检查下标合法，避免访问数组外的元素；-1 表示没有目标
    {
        return; // 本次处理结束，后面的语句不再执行
    }

    const cocos2d::Rect &rect = stations_[selectedStationIndex_].rect; // 取得已选工位的矩形，只读引用，不复制
    for (float pad : {2.0f, 4.0f, 6.0f}) // 依次用 2/4/6 三种外扩距离画边框，形成更明显的高亮
    {
        highlightNode_->drawRect( // 在高亮专用节点上绘制一圈边框
            cocos2d::Vec2(rect.getMinX() - pad, rect.getMinY() - pad), // 高亮框左下角向外扩 pad
            cocos2d::Vec2(rect.getMaxX() + pad, rect.getMaxY() + pad), // 高亮框右上角向外扩 pad
            cocos2d::Color4F::YELLOW); // 使用 Cocos 预定义黄色
    }
}


// 【6 供给保护】拿新鸡蛋/盘子前调用。至少有一张完全空桌才允许继续，避免手满后无法放回。
bool GameScene::hasEmptyTable() const
{
    for (std::size_t index = 0; index < emptyTables_.size(); ++index) // std::size_t 常用于数组长度/下标；逐个检查桌面
    {
        if (emptyTables_[index].IsEmpty() && tablePlateIds_[index] == nmk::kInvalidPlateId) // B 确认没有食物，并且 A 的记录也没有盘子，才是真正的空桌
        {
            return true; // 找到一张没有食物也没有盘子的桌子，立即返回 true，不必再检查剩余桌子
        }
    }
    return false; // 没有任何完全空桌，返回 false
}


// 【7 按 E 的入口】重新选目标 → 检查满桌保护 → 按工位类型调用 8/9/10 → 返回后刷新 11。
void GameScene::handleInteract()
{
    selectedStationIndex_ = findTargetStation(); // 按当前玩家位置和朝向重新找目标；结果是工位下标或 -1
    if (selectedStationIndex_ < 0 || selectedStationIndex_ >= static_cast<int>(stations_.size())) // 先检查下标合法，避免访问数组外的元素；-1 表示没有目标
    {
        feedbackText_ = "No station targeted. Move closer and face a station."; // 记录本次操作失败的原因，随后由 refreshVisuals 显示；本句只改提示
        refreshVisuals(); // 根据最新数据更新画面，进入函数 11 后再返回；不会凭空产生物品
        return; // 本次处理结束，后面的语句不再执行
    }

    const Station &target = stations_[selectedStationIndex_]; // target 是当前工位的只读引用；通过 .kind 判断类型，通过 .tableIndex 找桌子
    const bool isSupply = target.kind == StationKind::EggCrate || // 判断是否为发放新物品的供给处：鸡蛋箱或者盘架
                          target.kind == StationKind::PlateRack; // || 任意一项为真，isSupply 就为真
    if (isSupply && handKind_ == HandKind::None && !hasEmptyTable()) // 供给处+空手+无空桌时拦住取新物品；桌面取回不受此条件限制
    {
        feedbackText_ = "All tables are full. Pick up an item from a table first."; // 记录本次操作失败的原因，随后由 refreshVisuals 显示；本句只改提示
        refreshVisuals(); // 根据最新数据更新画面，进入函数 11 后再返回；不会凭空产生物品
        return; // 本次处理结束，后面的语句不再执行
    }

    if (target.kind == StationKind::EggCrate) // 分支一：当前面对鸡蛋箱
    {
        interactWithEggCrate(); // 进入函数 8，A 调用 B 的取蛋规则
    }
    else if (target.kind == StationKind::PlateRack) // 分支二：当前面对盘架；本次不会同时处理其他工位
    {
        interactWithPlateRack(); // 进入函数 9，A 调用 C 的盘子筛选规则
    }
    else if (target.kind == StationKind::EmptyTable) // 分支三：当前面对桌面
    {
        interactWithEmptyTable(target.tableIndex); // 进入函数 10；传桌号，不是 stations_ 工位下标
    }

    refreshVisuals(); // 根据最新数据更新画面，进入函数 11 后再返回；不会凭空产生物品
}


// 【8 A 对接 B：取蛋】检查手持类别 → B 写入 heldFood_ 并返回结果 → A 更新手持类别和提示。
void GameScene::interactWithEggCrate()
{
    if (handKind_ == HandKind::Plate) // 持盘时不能从鸡蛋箱再取蛋，进入拒绝分支
    {
        feedbackText_ = "Refused: Hand holds Plate #" + std::to_string(heldPlateId_) + ", cannot take Egg."; // 记录本次操作失败的原因，随后由 refreshVisuals 显示；本句只改提示
        return; // 结束本函数，回到 handleInteract() 的调用处，入口随后统一刷新画面
    }

    // 【调用 B 并返回】B 的 Take(Item& receiver) 内部检查接收方为空，再赋鸡蛋并返回 Ok；receiver 引用的就是 heldFood_。
    const nmk::FoodResult result = eggCrate_.Take(heldFood_); // 【A→B】Take 的 Item& 参数引用 heldFood_，成功时直接把鸡蛋写入它；返回操作结果
    if (result == nmk::FoodResult::Ok) // B 返回 Ok 才更新 A 的相关记录；失败时保留原物品
    {
        handKind_ = HandKind::Food; // A 把手持类别记为食物；具体食物内容已由 B 写入 heldFood_
        feedbackText_ = "Took 1 Raw Egg from Egg Crate."; // 记录本次操作结果，随后交给 refreshVisuals 显示；本句只改提示
    }
    else // 前面的条件不成立，执行这个分支
    {
        feedbackText_ = "Refused: Hand already holds food (" + std::string(nmk::ToString(result)) + ")."; // 记录本次操作失败的原因，随后由 refreshVisuals 显示；本句只改提示
    }
}


// 【9 A 对接 C：拿盘】A 整理在架盘号 → C 筛选可拿盘并写回编号 → A 记录它已经在手上。
void GameScene::interactWithPlateRack()
{
    if (handKind_ == HandKind::Food) // 持食物时不能再从盘架拿盘，进入拒绝分支
    {
        feedbackText_ = "Refused: Hand holds Raw Egg, cannot take a Plate."; // 记录本次操作失败的原因，随后由 refreshVisuals 显示；本句只改提示
        return; // 结束本函数，回到 handleInteract() 的调用处，入口随后统一刷新画面
    }
    if (handKind_ == HandKind::Plate) // 手里已有盘子，不能从盘架再拿第二只盘，进入拒绝分支
    {
        feedbackText_ = "Refused: Hand already holds Plate #" + std::to_string(heldPlateId_) + "."; // 记录本次操作失败的原因，随后由 refreshVisuals 显示；本句只改提示
        return; // 结束本函数，回到 handleInteract() 的调用处，入口随后统一刷新画面
    }

    // 【A/C 职责】A 知道盘子在哪里；C 知道候选盘子是否干净、可拿。两边检查组合起来才是正确取盘。
    std::vector<nmk::PlateId> rackIds; // 临时动态数组，保存 A 确认仍在盘架上的盘号；函数结束后局部数组销毁
    for (std::size_t id = 0; id < plateLocations_.size(); ++id) // 逐个盘号查询 A 保存的位置记录
    {
        if (plateLocations_[id] == PlateLocation::OnRack) // 只有物理位置在盘架上的盘子才加入候选，避免重复拿走手里/桌上的盘
        {
            rackIds.push_back(static_cast<nmk::PlateId>(id)); // 显式转换成 C 的盘号类型，加入候选数组末尾
        }
    }

    nmk::PlateId pickedId = nmk::kInvalidPlateId; // 准备输出变量：暂时没有选中盘子，C 成功后会通过指针写回有效盘号
    const nmk::PlateResult result = plateSystem_.pickFromRack( // 【A→C】筛选候选盘号；返回值表示成功/失败，此函数本身不修改 A 的盘子位置
        rackIds.empty() ? nullptr : rackIds.data(), // 候选为空传空指针，否则传连续数组首元素的地址；? : 是条件表达式
        rackIds.size(), // 告诉 C 候选数组的元素个数，不能仅有地址没有长度
        &pickedId); // 这里 & 是取地址，不是声明引用；C 通过该地址把选中的盘号写回 pickedId

    if (result == nmk::PlateResult::Ok) // C 确认有可拿的盘子后，再由 A 记录从盘架拿到手里
    {
        plateLocations_[pickedId] = PlateLocation::InHand; // 以盘号为下标，把该盘的物理位置更新为手中
        handKind_ = HandKind::Plate; // A：手持类别改为盘子
        heldPlateId_ = pickedId; // A：记住具体拿到的盘号；不是创建一只新盘子
        feedbackText_ = "Picked up Clean Plate #" + std::to_string(pickedId) + " from Rack."; // 记录本次操作结果，随后交给 refreshVisuals 显示；本句只改提示
    }
    else // 前面的条件不成立，执行这个分支
    {
        feedbackText_ = "Refused: No clean plate left on Rack (" + std::string(nmk::ToString(result)) + ")."; // 记录本次操作失败的原因，随后由 refreshVisuals 显示；本句只改提示
    }
}


// 【10 桌面取放】由 7 传入桌号。手里有物品就尝试放下；空手就尝试取回；一次只走一个分支。
// 分支顺序：持食物放下 → 持盘子放下 → 空手取食物 → 空手取盘子 → 桌面全空的提示。
void GameScene::interactWithEmptyTable(int tableIndex)
{
    if (tableIndex < 0 || tableIndex >= static_cast<int>(emptyTables_.size())) // 检查传入桌号合法，防止桌面数组越界
    {
        return; // 结束本函数，回到 handleInteract() 的调用处，入口随后统一刷新画面
    }

    // 【桌号对应】同一个 tableIndex 同时定位 B 的食材桌面和 A 的桌上盘号，两者都要检查以防叠放。
    nmk::EmptyTable &table = emptyTables_[tableIndex]; // & 声明引用：table 就是原桌面对象的别名，Put/Take 会修改原桌面
    nmk::PlateId &tablePlateId = tablePlateIds_[tableIndex]; // tablePlateId 是这张桌上盘号的引用，修改它就修改数组原元素
    const std::string tableName = "Table " + std::to_string(tableIndex + 1); // 数组从 0 编号，显示桌名时加 1；to_string 把数字转成字符串

    if (handKind_ == HandKind::Food) // 手里拿着食物，进入“尝试放食物到桌面”的分支
    {
        if (tablePlateId != nmk::kInvalidPlateId) // 桌上已经记录了盘子；无效盘号才表示没有盘子
        {
            feedbackText_ = "Refused: " + tableName + " already has Plate #" + std::to_string(tablePlateId) + "."; // 记录本次操作失败的原因，随后由 refreshVisuals 显示；本句只改提示
            return; // 结束本函数，回到 handleInteract() 的调用处，入口随后统一刷新画面
        }

        // 【放食物的先后】先让 B 放入，成功才清 A 的手；如果 Put 失败，手和桌子都保持原状。
        const nmk::FoodResult result = table.Put(heldFood_); // 【A→B】尝试把食物复制到桌面；Put 不会清空 A 的 heldFood_，成功后由 A 清手
        if (result == nmk::FoodResult::Ok) // B 返回 Ok 才更新 A 的相关记录；失败时保留原物品
        {
            heldFood_ = nmk::Item{}; // A：把手中的食物设为空；放桌时只在 B 确认成功后清手，避免丢失物品
            handKind_ = HandKind::None; // A：手持类别改为空手；具体物品数据须在相关语句中同步清理
            feedbackText_ = "Put Raw Egg on " + tableName + "."; // 记录本次操作结果，随后交给 refreshVisuals 显示；本句只改提示
        }
        else // 前面的条件不成立，执行这个分支
        {
            feedbackText_ = "Refused: " + tableName + " already has Egg (" + std::string(nmk::ToString(result)) + ")."; // 记录本次操作失败的原因，随后由 refreshVisuals 显示；本句只改提示
        }
        return; // 结束本函数，回到 handleInteract() 的调用处，入口随后统一刷新画面
    }

    if (handKind_ == HandKind::Plate) // 手里拿着盘子，进入“尝试放盘到桌面”的分支
    {
        if (!table.IsEmpty()) // B 的食材桌面非空；! 把“为空”的结果取反
        {
            feedbackText_ = "Refused: " + tableName + " already has Egg, cannot put Plate #" + std::to_string(heldPlateId_) + "."; // 记录本次操作失败的原因，随后由 refreshVisuals 显示；本句只改提示
            return; // 结束本函数，回到 handleInteract() 的调用处，入口随后统一刷新画面
        }
        if (tablePlateId != nmk::kInvalidPlateId) // 桌上已经记录了盘子；无效盘号才表示没有盘子
        {
            feedbackText_ = "Refused: " + tableName + " already has Plate #" + std::to_string(tablePlateId) + "."; // 记录本次操作失败的原因，随后由 refreshVisuals 显示；本句只改提示
            return; // 结束本函数，回到 handleInteract() 的调用处，入口随后统一刷新画面
        }

        // 【放盘子的先后】先记住桌上盘号和盘子位置，最后清手；若先清 heldPlateId_ 就会丢失要移动的编号。
        tablePlateId = heldPlateId_; // 把手中盘号记录到这张桌上；这里只移动编号，不新建餐盘
        plateLocations_[heldPlateId_] = PlateLocation::OnTable; // 同时更新该盘的物理位置为桌上，再清理手中盘号
        heldPlateId_ = nmk::kInvalidPlateId; // A：手中不再记录任何盘子编号
        handKind_ = HandKind::None; // A：手持类别改为空手；具体物品数据须在相关语句中同步清理
        feedbackText_ = "Put Plate #" + std::to_string(tablePlateId) + " on " + tableName + "."; // 记录本次操作结果，随后交给 refreshVisuals 显示；本句只改提示
        return; // 结束本函数，回到 handleInteract() 的调用处，入口随后统一刷新画面
    }

    // 空手尝试从桌面取回（食材或同盘号）
    if (!table.IsEmpty()) // B 的食材桌面非空；! 把“为空”的结果取反
    {
        // 【取回食物】B 的 Take(Item& out) 成功时负责“写接收方并清桌面”，A 只需补上手持类别和反馈。
        const nmk::FoodResult result = table.Take(heldFood_); // 【A→B】成功时 B 把桌面物品写入 heldFood_ 并清空原桌面；失败不改双方
        if (result == nmk::FoodResult::Ok) // B 返回 Ok 才更新 A 的相关记录；失败时保留原物品
        {
            handKind_ = HandKind::Food; // A 把手持类别记为食物；具体食物内容已由 B 写入 heldFood_
            feedbackText_ = "Took Raw Egg back from " + tableName + "."; // 记录本次操作结果，随后交给 refreshVisuals 显示；本句只改提示
        }
        else // 前面的条件不成立，执行这个分支
        {
            feedbackText_ = "Refused: Cannot take Egg (" + std::string(nmk::ToString(result)) + ")."; // 记录本次操作失败的原因，随后由 refreshVisuals 显示；本句只改提示
        }
        return; // 结束本函数，回到 handleInteract() 的调用处，入口随后统一刷新画面
    }

    if (tablePlateId != nmk::kInvalidPlateId) // 桌上已经记录了盘子；无效盘号才表示没有盘子
    {
        // 【取回盘子】移动的是同一盘号；同时更新手、桌子、位置三处记录，避免丢盘或复制盘。
        heldPlateId_ = tablePlateId; // 取回桌上原盘号，所以拿回的是同一只盘
        tablePlateId = nmk::kInvalidPlateId; // 桌上不再记录盘子，避免同一只盘同时出现在桌上和手上
        plateLocations_[heldPlateId_] = PlateLocation::InHand; // 同步这只盘子的物理位置为手中
        handKind_ = HandKind::Plate; // A：手持类别改为盘子
        feedbackText_ = "Took Plate #" + std::to_string(heldPlateId_) + " back from " + tableName + "."; // 记录本次操作结果，随后交给 refreshVisuals 显示；本句只改提示
        return; // 结束本函数，回到 handleInteract() 的调用处，入口随后统一刷新画面
    }

    feedbackText_ = tableName + " is empty."; // 记录本次操作结果，随后交给 refreshVisuals 显示；本句只改提示
}


// 【11 数据变画面】由 init()、交互入口、目标变化时调用；只读取最新数据并更新文字和图形。
void GameScene::refreshVisuals()
{
    // 【显示原则】物品逻辑已由前面的函数完成，这里仅按数据清图重画；清绘图节点不等于清物品。
    itemsNode_->clear(); // 清除上一帧桌面物品图案，然后根据当前数据重画；不会清空真实食物/盘子数据

    if (handKind_ == HandKind::Food) // 读取手持类别：有食物时显示鸡蛋文字；当前阶段可拿取的食物只有鸡蛋
    {
        if (handItemLabel_ != nullptr) // 手持文字存在才调用其方法
        {
            handItemLabel_->setString("Egg"); // Cocos 的 setString 改文字；本阶段手持食物只显示鸡蛋
        }
    }
    else if (handKind_ == HandKind::Plate) // 如果不是食物而是盘子，显示盘号
    {
        if (handItemLabel_ != nullptr) // 手持文字存在才调用其方法
        {
            handItemLabel_->setString("P#" + std::to_string(heldPlateId_)); // 把手中的盘号拼成角色头上的 P#编号
        }
    }
    else if (handItemLabel_ != nullptr) // 空手且文字节点存在时，清掉之前的物品说明
    {
        handItemLabel_->setString(""); // 空字符串让角色头顶不显示物品文字
    }

    // 【工位遍历】初始化时画工位；refreshVisuals 中则读取工位位置来画桌面物品。
    for (const auto &station : stations_) // 范围 for 逐个读取工位；auto 推导类型，& 避免复制，const 禁止通过它修改
    {
        if (station.kind != StationKind::EmptyTable) // 这里只刷新桌面图案，鸡蛋箱/盘架不走桌面绘制逻辑
        {
            continue; // 跳过当前工位，继续检查 for 循环中的下一个工位
        }

        const int idx = station.tableIndex; // 取桌号作为下标，而不是工位下标
        const cocos2d::Vec2 center(station.rect.getMidX(), station.rect.getMidY() - 6.0f); // 计算桌上物品的绘制中心，略低于台面中心

        if (!emptyTables_[idx].IsEmpty()) // 读取 B 的桌面数据：有食物就画鸡蛋占位图
        {
            itemsNode_->drawSolidCircle(center, 12.0f, 0.0f, 16, cocos2d::Color4F(0.98f, 0.90f, 0.55f, 1.0f)); // Cocos 画淡黄实心圆：中心、半径、起始角、分段数、颜色
            if (idx < static_cast<int>(tableItemLabels_.size())) // 确认对应文字节点下标存在，再访问数组
            {
                tableItemLabels_[idx]->setString("Raw Egg"); // 该桌的文字更新为生鸡蛋
            }
        }
        else if (tablePlateIds_[idx] != nmk::kInvalidPlateId) // 没有食物但有盘号时，绘制盘子
        {
            itemsNode_->drawSolidCircle(center, 14.0f, 0.0f, 20, cocos2d::Color4F(0.92f, 0.96f, 1.0f, 1.0f)); // 画稍大的浅色圆表示盘子，与鸡蛋占位图区分
            if (idx < static_cast<int>(tableItemLabels_.size())) // 确认对应文字节点下标存在，再访问数组
            {
                tableItemLabels_[idx]->setString("Plate #" + std::to_string(tablePlateIds_[idx])); // 显示这张桌上那只盘子的编号
            }
        }
        else if (idx < static_cast<int>(tableItemLabels_.size())) // 食物和盘子都没有时，更新为空桌文字
        {
            tableItemLabels_[idx]->setString("Empty"); // 桌面显示为空；只是显示，不在这里修改物品
        }
    }

    if (rackLabel_ != nullptr) // 盘架文字节点存在才进行设置或刷新
    {
        std::string rackText = "Rack:"; // 开始拼盘架上剩余盘号的文字
        bool anyOnRack = false; // 暂时认为没有盘子在架上，找到后改为 true
        for (std::size_t id = 0; id < plateLocations_.size(); ++id) // 逐个盘号查询 A 保存的位置记录
        {
            if (plateLocations_[id] == PlateLocation::OnRack) // 只有物理位置在盘架上的盘子才加入候选，避免重复拿走手里/桌上的盘
            {
                rackText += " #" + std::to_string(id); // 把当前盘号接到盘架文字后面
                anyOnRack = true; // 至少找到一只盘子在架上
            }
        }
        if (!anyOnRack) // 遍历后仍没有在架盘子
        {
            rackText += " Empty"; // 给盘架文字接上 Empty
        }
        rackLabel_->setString(rackText); // 将拼好的盘架文字交给 Cocos 显示
    }

    if (handStatusLabel_ != nullptr) // 底部状态文字存在才操作
    {
        std::string handText = "Hand: Empty"; // 底部手持说明默认是空手，根据当前类别再覆盖
        if (handKind_ == HandKind::Food) // 读取手持类别：有食物时显示鸡蛋文字；当前阶段可拿取的食物只有鸡蛋
        {
            handText = "Hand: Raw Egg"; // 底部显示拿着生鸡蛋
        }
        else if (handKind_ == HandKind::Plate) // 如果不是食物而是盘子，显示盘号
        {
            handText = "Hand: Clean Plate #" + std::to_string(heldPlateId_); // 本阶段只拿净盘，显示净盘及其编号
        }

        std::string targetText = "None"; // 当前目标文字默认无目标
        if (selectedStationIndex_ >= 0 && selectedStationIndex_ < static_cast<int>(stations_.size())) // 有合法目标下标时才能读取目标名字
        {
            targetText = stations_[selectedStationIndex_].label; // 读取当前目标工位的显示名称
        }
        handStatusLabel_->setString(handText + "   |   Target: " + targetText + "   (Press E)"); // 合并手持状态、目标和操作说明，一次更新底部文字
    }

    if (feedbackLabel_ != nullptr) // 反馈文字存在才设置或更新
    {
        feedbackLabel_->setString(feedbackText_); // 把之前记录的成功/失败原因显示出来，显示动作不改变操作结果
    }
}


// 【每帧循环】由 Cocos 在 scheduleUpdate() 后每帧调用：方向 → 归一化 → 分轴碰撞移动 → 选目标/更新显示。
void GameScene::update(float dt)
{
    // 【每帧 1】把四个按键状态变成二维方向，反向按键相互抵消。
    const float x = (moveRight_ ? 1.0f : 0.0f) // 按右键贡献 +1，未按贡献 0；下一行减去左键贡献
                  - (moveLeft_  ? 1.0f : 0.0f); // 左右同时按时 1-1=0；只按左时 0-1=-1
    const float y = (moveUp_    ? 1.0f : 0.0f) // 上键贡献 +1，下一行减去下键贡献
                  - (moveDown_  ? 1.0f : 0.0f); // 上下同时按时相互抵消

    if (x != 0.0f || y != 0.0f) // 至少有一个方向分量不为零才移动；静止时保留上一次朝向
    {
        facing_.set(x, y); // 把本次方向写入朝向向量
        facing_.normalize(); // 方向长度变为 1；例如 (1,1) 约变为 (0.707,0.707)，防止斜走更快
        if (facingMarker_ != nullptr) // 朝向标记存在才更新其位置
        {
            facingMarker_->setPosition(facing_ * (kPlayerHalfSize - 4.0f)); // 用朝向向量乘距离，将黄色块放在角色朝向的一侧
        }

        // 【每帧 2】单位朝向保证斜走与直走总速度相同，分别检查 x/y 碰撞。
        const float speed = 220.0f; // 速度是每秒 220 个场景坐标单位
        const cocos2d::Vec2 step = facing_ * (speed * dt); // 本帧位移=单位方向×速度×时间；dt 用秒，保证不同帧率下速度一致
        const float nextX = player_->getPositionX() + step.x; // 先算横向候选位置，还没有真的移动
        if (canMoveTo(nextX, player_->getPositionY())) // 用候选 x 和当前 y 检查边界/障碍，允许才移动 x
        {
            player_->setPositionX(nextX); // 横向检查通过，真正更新角色 x
        }

        const float nextY = player_->getPositionY() + step.y; // 再算纵向候选位置
        if (canMoveTo(player_->getPositionX(), nextY)) // 用已经更新的 x 检查候选 y；分轴检查允许角色沿障碍边缘滑动
        {
            player_->setPositionY(nextY); // 纵向检查通过，真正更新角色 y
        }
    }

    // 【每帧 3】根据新的位置和保留的朝向选目标；本帧不会因为靠近台子就自动拿取，仍需按 E。
    const int nextTarget = findTargetStation(); // 移动处理完再找当前可交互目标，得到工位下标或 -1
    if (nextTarget != selectedStationIndex_) // 只有目标发生变化时，才重画高亮并更新目标文字
    {
        selectedStationIndex_ = nextTarget; // 把新目标保存为场景成员，供高亮和按 E 操作使用
        updateHighlight(); // 根据目标编号更新黄色高亮框，进入函数 5 后再返回
        refreshVisuals(); // 根据最新数据更新画面，进入函数 11 后再返回；不会凭空产生物品
    }
}
// === [本步新增：A与B/C对接的中文讲解注释] end ===
