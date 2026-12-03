// Classes/Plates/PlateSystem.h
// C 第一项任务：盘子数量和状态规则（分支 feat/c-plate-cycle）
//
// 依据：
//   小组协作操作指南 第 12 页「C 的统一规则：盘子与订单」
//   小组协作操作指南 第 10 页「合作接口：谁保存，谁修改」
//   小组协作操作指南 第 3 页「玩家究竟怎么玩」
//
// 数据归属（第 10 页表格）：
//   盘子编号、状态、所装食物编号 —— 唯一维护者 C / PlateSystem。
//   B 只能请求装盘，A 只能引用盘号，UI 只读真实记录；
//   任何一方都不许在外部另存一份盘状态或“剩余盘子”计数。
//
// 一个盘子任意时刻只处于一个状态；状态本身已经隐含位置
// （净空在盘架、脏盘在回收台、正在洗在水槽、装菜在手里或装盘台、待回收在出餐口），
// 所以本类不再保存“手里/台面”位置字段，位置由 A 的手持编号表达。

#ifndef NIGHTMARKETKITCHEN_PLATES_PLATESYSTEM_H
#define NIGHTMARKETKITCHEN_PLATES_PLATESYSTEM_H

#include <cstddef>
#include <cstdint>
#include <vector>

namespace nmk {

// 盘子编号：0 .. N-1，创建时分配，整个生命周期不变（第 12 页“盘子编号保持不变”）。
using PlateId = std::uint32_t;
constexpr PlateId kInvalidPlateId = static_cast<PlateId>(-1);

// 盘内所装食物编号。这里只存编号，不持有 FoodItem，避免与 B 的 FoodSystem 重复记账。
using FoodTag = std::uint32_t;
constexpr FoodTag kEmptyFoodTag = 0;

// 盘子状态循环（第 12 页）：
//   净空盘 -> 装菜盘 -> 交单后待回收 -> 回收台脏盘 -> 水槽正在洗 -> 净空盘
enum class PlateState : std::uint8_t {
    Free = 0,         // 净空盘：可以直接装菜
    Loaded,           // 装菜盘：盘里有一份成品菜
    AwaitingReturn,   // 交单后待回收：菜已被消耗，原盘等待回收计时
    Dirty,            // 回收台脏盘：可以取走送进空水槽
    Washing,          // 水槽正在洗：进度按按住 F 的时间推进
};

// 失败原因要能直接显示给玩家（第 12 页“交付失败原因”“拒绝并保留原物品”）。
enum class PlateResult : std::uint8_t {
    Ok = 0,
    InvalidPlateId,   // 盘号不存在
    PlateNotFree,     // 该盘不是净空盘：脏盘/装菜盘/正在洗/待回收都装不了菜
    NoFoodToPlate,    // 没有有效食物编号，等于没菜可装
    PlateNotLoaded,   // 该盘里没有菜，不能交单（同一盘不能重复得分）
    PlateNotDirty,    // 该盘不是回收台的脏盘，不能放进水槽
    PlateNotWashing,  // 该盘不在水槽里
    SinkOccupied,     // 水槽已被占用：一次只能洗一只
    WashNotFinished,  // 没洗满时长，不能取走
    NoFreePlate,      // 当前没有净空盘
};

// 调试/日志用；界面文案由 C 的 UI 模块负责，规则层不拼中文。
const char* ToString(PlateResult result);
const char* ToString(PlateState state);

// 盘子数量：本组规定一局固定 4 只。
// 文档第 3 页的“原型先用 2 只”是最小原型建议（用最少盘子先把流程跑通），
// 不是最终值；数量仍由构造函数参数决定，方便试玩时调整。
constexpr std::uint32_t kPlateCount = 4;

// 文档里的原型值。只用于验证“总数随 N 变化仍守恒”，不是上线配置。
constexpr std::uint32_t kPrototypePlateCount = 2;

// 回收与洗盘时长。第 3 页：先各用 3 秒，是本组初始建议值，由试玩调整。
constexpr float kReturnDelaySec = 3.0f;
constexpr float kWashDurationSec = 3.0f;

struct Plate {
    PlateId id = kInvalidPlateId;
    PlateState state = PlateState::Free;
    FoodTag foodTag = kEmptyFoodTag;
    float returnTimer = 0.0f;   // 待回收剩余秒数
    float washProgress = 0.0f;  // 已洗秒数；松开 F 只暂停推进，不清零
};

class PlateSystem {
public:
    explicit PlateSystem(std::uint32_t plateCount = kPlateCount);

    // A / GameSession 每帧调用，dt 是 A 传来的本帧时间
    // （第 10 页：B/C 共用同一 dt，不另起独立实时计时）。
    // 暂停时 A 传 0，回收计时与洗盘进度自然冻结。
    // washHeld：玩家这一刻是否按住 F（下一轮由 SinkStation 的工位接口传入）。
    void update(float dt, bool washHeld);
    void update(float dt);

    // 重开：所有盘回到净空盘，清空回收计时、洗盘进度与水槽占用
    // （第 12 页“重开重建初始盘数、位置、订单和分数”）。
    void reset();

    // ---- 三个约定调用里属于 C 的两个（第 10 页） ----

    // 装盘：B 提供一份熟食编号和盘号；C 检查盘子干净且空。
    // 校验成功才记下 foodTag，B 负责清空食物原来的位置；
    // 失败时本系统状态完全不变，B 那边的食物也保留，不能两边都留着同一份食物。
    PlateResult tryPlate(PlateId id, FoodTag foodTag);

    // 交单：A 传盘号；C 读取盘内内容，一次性结算后把原盘转入待回收。
    // 成功只消耗菜（foodTag 清零），原盘进入回收计时；失败保留整盘并返回原因。
    // “匹配有效订单并计分”属于 OrderSystem（下一轮 C1）：盘号一旦离开 Loaded，
    // 同一盘第二次交单必然失败，天然满足“一次操作只能结算一次”。
    PlateResult tryServe(PlateId id, FoodTag* outFoodTag);

    // ---- 水槽侧（下一轮 SinkStation 的 interact 会包住这两个入口） ----

    // 从回收队列取一只脏盘放入空水槽：一次只能一只。
    PlateResult tryBeginWash(PlateId id);

    // 洗满 kWashDurationSec 后 E 取走 -> 净空盘。
    PlateResult tryFinishWash(PlateId id);

    // ---- 只读查询：给 UI 和 A 引用，画面照记录显示，不另造业务数据 ----

    bool isValidId(PlateId id) const;
    std::uint32_t plateCount() const;
    PlateState state(PlateId id) const;
    FoodTag foodTag(PlateId id) const;
    float returnTimer(PlateId id) const;
    float washProgress(PlateId id) const;
    PlateId sinkPlate() const;  // 当前在水槽里的盘，kInvalidPlateId 表示空

    // 查一只净空盘；没有就返回 NoFreePlate，不打乱任何状态。
    PlateResult findFreePlate(PlateId* outId) const;

    std::size_t countInState(PlateState state) const;

    // 总数 = 净空盘 + 装菜盘 + 待回收盘 + 脏盘 + 正在洗的盘。
    // 返回各状态之和，因此它同时是一条守恒校验：必须恒等于 plateCount()。
    std::size_t countAll() const;

    // 不变量：编号连续、总数守恒、水槽至多一只、正在洗的盘必须就是水槽那只。
    bool checkInvariants() const;

private:
    Plate* find(PlateId id);
    const Plate* find(PlateId id) const;

    std::vector<Plate> plates_;
    PlateId sinkPlate_ = kInvalidPlateId;
};

}  // namespace nmk

#endif  // NIGHTMARKETKITCHEN_PLATES_PLATESYSTEM_H