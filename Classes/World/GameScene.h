// === [本步新增：A与B/C对接的中文讲解注释] begin ===
// 阅读顺序：先看 GameScene.cpp 顶部的运行路线，再按函数前的编号阅读。
// 本文件只声明“场景有哪些功能、需要保存哪些数据”；函数怎样执行写在 .cpp 中。
// 来源：cocos2d:: 开头的类型来自引擎；std:: 开头来自 C++ 标准库；nmk:: 开头来自团队模块。
// A 负责输入、地图、目标选择、物品位置和画面；B 负责食材/桌面规则；C 负责餐盘规则。
// 注意：声明顺序不等于运行顺序。成员变量名末尾的 _ 是命名习惯，不是 C++ 特殊语法。

#pragma once // 防止同一个头文件被重复包含；这是编译阶段的指令

#include "cocos2d.h" // 引入 Cocos 的 Scene、DrawNode、键盘事件等声明
#include <vector> // 引入 C++ 标准库动态数组 std::vector
#include "Gameplay/EggCrate.h" // 引入 B 的鸡蛋箱类；A 通过 Take() 取蛋
#include "Gameplay/EmptyTable.h" // 引入 B 的食材桌面类；A 通过 Put()/Take() 放入和取出食物
#include "Plates/PlateSystem.h" // 引入 C 的餐盘系统、盘子编号和结果类型

class GameScene : public cocos2d::Scene // A 的场景类公开继承 Cocos 的 Scene，获得场景的基础能力
{
public: // 公开部分：引擎和其他代码可以调用这些成员
    CREATE_FUNC(GameScene); // Cocos 宏：生成 create() 创建函数，其中会创建对象并调用 init()

    bool init() override; // 初始化场景；bool 表示返回成功/失败，override 表示重写基类的虚函数
    void update(float dt) override; // 每帧更新；dt 是本帧与上一帧的时间间隔，单位为秒；void 表示无返回值

private: // 私有部分：场景内部使用的辅助函数和成员数据
    void setMoveKey(cocos2d::EventKeyboard::KeyCode key, bool isPressed); // A：把 WASD 的按下/松开记录成四个布尔值
    bool canMoveTo(float centerX, float centerY) const; // A：检查角色移动到这个中心坐标后是否越界/撞物；末尾 const 表示此函数不修改场景成员值

    enum class StationKind // A 自定义的枚举类型：一个工位属于以下哪一种；枚举值写作 StationKind::EggCrate 等
    {
        EggCrate = 0, // 工位类型：鸡蛋箱；这里是枚举选项，不是 B 的鸡蛋箱对象
        PlateRack, // 工位类型：盘架；下一个枚举值自动递增
        EmptyTable // 工位类型：可临时放物品的桌子
    };

    struct Station // A 的结构体，把一个工位的类型、矩形区域、桌子编号和显示名字放在一起
    {
        StationKind kind = StationKind::EmptyTable; // 这个工位的类型，默认是桌子
        cocos2d::Rect rect; // 工位的矩形位置和大小，供绘图、碰撞、交互范围判断使用
        int tableIndex = -1; // 对应 emptyTables_ 的下标；0 为第一张桌，1 为第二张；非桌子用 -1
        const char *label = ""; // 只读文字的指针，用作工位显示名字；* 表示声明指针
    };

    enum class HandKind // A 自定义的手持类别；只表示类别，具体食物/盘号在另外的成员中保存
    {
        None = 0, // 空手
        Food, // 手中有食物；具体内容看 heldFood_
        Plate // 手中有盘子；具体盘号看 heldPlateId_
    };

    enum class PlateLocation // A 自定义的盘子物理位置；与 C 记录的干净/脏等餐盘状态是不同信息
    {
        OnRack = 0, // 这只盘子在盘架上
        InHand, // 这只盘子在玩家手里
        OnTable // 这只盘子在桌上；具体桌号由 tablePlateIds_ 记录
    };

    int findTargetStation() const; // A：按距离和朝向选出一个工位，返回 stations_ 下标，未找到返回 -1
    void updateHighlight(); // A：为选中的工位绘制黄色框
    void handleInteract(); // A：按 E 后的交互入口，检查目标并分派给下方三个函数
    bool hasEmptyTable() const; // A：找一张既没有食物、也没有盘子的桌子，供满桌保护使用
    void interactWithEggCrate(); // A→B：调用 EggCrate::Take，把鸡蛋接到 heldFood_，成功后更新手持类别
    void interactWithPlateRack(); // A→C：提交盘架候选盘号给 pickFromRack，成功后记录盘号和位置
    void interactWithEmptyTable(int tableIndex); // A→B/场景位置记录：处理指定桌子的食物或盘子取放
    void refreshVisuals(); // A：读取当前数据，更新手上、桌上、盘架的图形和提示；不负责产生物品

    static constexpr float kPlayerHalfSize = 18.0f; // 类内编译期常量：角色半宽/半高为 18，完整碰撞盒为 36×36；f 表示 float 字面量

    cocos2d::DrawNode *player_ = nullptr; // 指向角色绘图节点；nullptr 表示还没创建，init() 中再赋值
    cocos2d::Rect floorRect_; // A：允许角色活动的地板矩形
    std::vector<cocos2d::Rect> obstacles_; // A：所有墙和工位的碰撞矩形；vector 是能增减元素的动态数组

    bool moveRight_ = false; // D 键是否按住；false 为未按，true 为按住
    bool moveLeft_ = false; // A 键是否按住
    bool moveUp_ = false; // W 键是否按住
    bool moveDown_ = false; // S 键是否按住

    cocos2d::Vec2 facing_ = cocos2d::Vec2(0.0f, 1.0f); // 玩家朝向向量；默认朝上 (0,1)，停止移动后保留最近的朝向
    cocos2d::DrawNode *facingMarker_ = nullptr; // 角色身上的黄色小块，用来显示朝向
    cocos2d::DrawNode *highlightNode_ = nullptr; // 专门画工位高亮框，刷新时只清这一层
    cocos2d::DrawNode *itemsNode_ = nullptr; // 专门画桌上鸡蛋/盘子的圆形占位图案
    cocos2d::Label *handStatusLabel_ = nullptr; // 底部的手持类别和当前目标文字
    cocos2d::Label *feedbackLabel_ = nullptr; // 底部操作成功或失败的提示文字
    cocos2d::Label *rackLabel_ = nullptr; // 盘架上剩余盘号的文字
    std::vector<cocos2d::Label *> tableItemLabels_; // 每张桌子对应一个文字节点；按桌号下标查询
    cocos2d::Label *handItemLabel_ = nullptr; // 角色头上的手持物品文字，作为角色的子节点一起移动

    std::vector<Station> stations_; // 全部工位；下标是“工位编号”，不要与桌号/盘号混淆
    int selectedStationIndex_ = -1; // 当前选中的工位下标；-1 表示没有目标
    bool interactKeyDown_ = false; // E 键是否已经按住，用来阻止系统长按重复触发交互

    HandKind handKind_ = HandKind::None; // A 记录手持类别：空手/食物/盘子
    nmk::Item heldFood_; // B 的物品类型，A 用它保存手中的食物；默认构造表示空物品
    nmk::PlateId heldPlateId_ = nmk::kInvalidPlateId; // C 的盘子编号类型；无效编号表示手中没有盘子

    nmk::EggCrate eggCrate_; // B 写的鸡蛋箱对象，由 A 在取蛋时调用它的 Take()
    std::vector<nmk::EmptyTable> emptyTables_; // B 写的食材桌面对象数组；这里只存食物，不存盘子编号
    std::vector<nmk::PlateId> tablePlateIds_; // A 记录每张桌上的盘号；下标是桌号，元素值是盘号
    nmk::PlateSystem plateSystem_; // C 写的餐盘系统对象，负责餐盘状态和拿取资格等规则
    std::vector<PlateLocation> plateLocations_; // A 记录每只盘子在哪里；下标是盘号，元素值是位置枚举
    std::string feedbackText_ = "Walk with WASD, face a station, press E to interact."; // A 保存最近的操作提示，refreshVisuals() 再把它显示出来
};
// === [本步新增：A与B/C对接的中文讲解注释] end ===
