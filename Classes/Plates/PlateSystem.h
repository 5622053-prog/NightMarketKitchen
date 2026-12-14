// Classes/Plates/PlateSystem.h
// C 的盘子规则（阶段 1 复核版，2026-12-06；分支 feat/c-plate-cycle）
//
// 依据（现行，取代旧手册的页码引用）：
//   最终要求/夜市游戏_六阶段小组协作任务单.pdf
//     阶段 1「共同起点」：C 实际运行固定盘数、回收、洗盘、重置检查，并把自检调用方法写给 A
//     阶段 2「移动、碰撞与拿放」：盘架/手里/桌上的位置由 A 统一维护，C 只判盘号是否有效、是否净空
//     阶段 3「做出并交付一份煎蛋」：接回收倒计时、按住 F 洗盘；空盘、生蛋、焦蛋、已交过的盘都不得分
//     阶段 5「第二关炭火串摊」：同一盘可逐件加入；原有盘号与洗盘循环继续使用
//   最终要求/双地图设计与三人分工(1).pdf
//     第 2 页：C 管理固定盘子编号；交单后原盘进回收，洗净后才能再次装菜
//     第 6 页 C 第三次提交：固定数量的盘与洗盘，提供加熟菜、退回和洗净的方法
//   （旧版《小组协作操作指南》《三人开发操作手册》《每次写代码的操作流程》的页码已作废）
//
// 数据归属：盘号、状态、盘内成品编号、回收计时、洗盘进度，唯一维护者 C。
// B 只能请求装盘，A 只能引用盘号，界面只读；
// 任何人不得在外部另存一份盘状态或“剩余盘数”，否则重开和暂停时必然对不上。
//
// 位置不记在这里：净盘在盘架、装菜在装盘台或手里、脏盘在回收台、正在洗在水槽。
// 阶段 2 起，盘子的位置（盘架 / 玩家手里 / 某张桌上）由 A 统一维护，C 只提供查询；
// 所以“这只盘还在不在盘架”只能由 A 的位置记录回答，不能只看 C 的 Free 状态。
//
// 状态循环（盘号 0..N-1 自创建起不变）：
//
//   Free ──tryPlate──▶ Loaded ──tryServe──▶ AwaitingReturn
//                          └──tryDiscardDish──▶ Dirty（倒掉盘中菜）
//     ▲                 │  ▲                        │ update 累计满 returnDelay_
//     │                 │  └──tryAddItem（双拼补第二件）│
//     │                 ▼                           ▼
//     └──tryFinishWash── Washing ◀──tryBeginWash── Dirty
//
// 双拼：先 tryPlate 放第一件，再 tryAddItem 放第二件，盘始终是 Loaded；
// 「这盘够不够一份菜」由菜谱/订单按 itemCount() + item() 整盘核对，不写在状态机里。
// 盘数：kPlateCount 只是默认值。实际数量由关卡配置传给构造函数
//       （试玩起点：第一关 4 只、第二关 5 只；第二关多一只是给双拼的“半盘等第二件”留的）。
// 时长：回收、洗盘各 3 秒是初始建议值，同样由构造函数传入，试玩后按关卡调整。

#ifndef NIGHTMARKETKITCHEN_PLATES_PLATESYSTEM_H
#define NIGHTMARKETKITCHEN_PLATES_PLATESYSTEM_H

#include <cstddef>
#include <cstdint>
#include <vector>

namespace nmk {

// 盘子编号：0 .. N-1，创建时分配，整个生命周期不变。
using PlateId = std::uint32_t;
constexpr PlateId kInvalidPlateId = static_cast<PlateId>(-1);

// 盘内所装成品编号。只存编号，不持有 FoodItem，避免与 B 的食材模块重复记账。
// 一盘可以装多件（双拼 = 一根烤青椒 + 一根熟香菇牛肉串）：先 tryPlate 放第一件，
// 再 tryAddItem 逐件补，最多 kMaxItemsPerPlate 件。状态始终是 Loaded，
// “这盘够不够一份菜”由 C 的菜谱/订单模块按整盘内容判定，不写死在状态机里。
//
// 编号为 0 表示盘里没菜。B 的 Gameplay/FoodTypes.h 里已经定义了同名的
// using FoodTag 与 kEmptyFoodTag（0），所以这里只保留类型别名、不再定义常量，
// 否则两个头文件被同一个 .cpp 包含时会「重定义」编译失败。
using FoodTag = std::uint32_t;

// 每盘最多几件。双拼两件；以后出现三件菜只改这个常量，状态机和接口都不动。
constexpr std::size_t kMaxItemsPerPlate = 2;

// 盘子状态循环：
//   净空盘 → 装菜盘 → 交单后待回收 → 回收台脏盘 → 水槽正在洗 → 净空盘
enum class PlateState : std::uint8_t {
    Free = 0,         // 净空盘：可以直接装菜
    Loaded,           // 装菜盘：盘里有成品菜（1~2 件；半盘等补料时也是 Loaded）
    AwaitingReturn,   // 交单后待回收：菜已被消耗，原盘等待回收计时
    Dirty,            // 回收台脏盘：可以取走送进空水槽
    Washing,          // 水槽正在洗：进度按按住 F 的时间推进
};

// 失败原因要能直接变成玩家看得懂的提示；失败一律不改状态、不吞物品。
enum class PlateResult : std::uint8_t {
    Ok = 0,
    InvalidPlateId,   // 盘号不存在
    PlateNotFree,     // 该盘不是净空盘：脏盘/装菜盘/正在洗/待回收都装不了菜
    NoFoodToPlate,    // 没有有效成品编号，等于没菜可装
    PlateNotLoaded,   // 该盘里没有菜，不能交单（同一盘不能重复得分）
    PlateNotDirty,    // 该盘不是回收台的脏盘，不能放进水槽
    PlateNotWashing,  // 该盘不在水槽里，或不是水槽里那一只
    SinkOccupied,     // 水槽已被占用：一次只能洗一只
    WashNotFinished,  // 没洗满时长，不能取走
    PlateFull,        // 盘里已经装到上限（双拼两件），不能再加
    NoFreePlate,      // 当前没有净空盘
};

// 调试/日志用；界面文案由 C 的界面模块负责，规则层不拼中文。
const char* ToString(PlateResult result);
const char* ToString(PlateState state);

// 默认盘数：一局 4 只（两口锅并行 + 一只余量，且保证“盘用尽→洗回”真的会被走到）。
// 第二关建议传 5（双拼的半盘在等第二件时也要占一只）。数量由关卡配置决定，这里只是默认值。
constexpr std::uint32_t kPlateCount = 4;

// 文档里的原型值：只用于验证“总数随 N 变化仍守恒”，不是上线配置。
constexpr std::uint32_t kPrototypePlateCount = 2;

// 回收与洗盘的默认时长；由构造函数参数覆盖，试玩后按关卡调整。
constexpr float kReturnDelaySec = 3.0f;
constexpr float kWashDurationSec = 3.0f;

struct Plate {
    PlateId id = kInvalidPlateId;
    PlateState state = PlateState::Free;
    // Loaded 时至少 1 件、最多 kMaxItemsPerPlate 件；其它状态必须为空。
    // 用 vector 是为了双拼能逐件加入；每只盘最多 2 件，开销可以忽略。
    std::vector<FoodTag> items;
    float returnTimer = 0.0f;   // 待回收剩余秒数
    float washProgress = 0.0f;  // 已洗秒数；松开 F 只暂停推进，不清零
};

class PlateSystem {
public:
    // plateCount 传 0 时退回 kPlateCount（配置写错也不至于变成“没有盘子”的死局）；
    // 时长传 0 或负数时退回默认值。三个参数都有默认值，旧调用写法仍然有效。
    explicit PlateSystem(std::uint32_t plateCount = kPlateCount,
                         float returnDelaySec = kReturnDelaySec,
                         float washDurationSec = kWashDurationSec);

    // A / GameScene 每帧调用，dt 是 A 传来的本帧时间（B、C 共用同一份 dt，不另起实时计时）。
    // 暂停时 A 传 0，回收计时与洗盘进度自然冻结。
    // washHeld：玩家这一刻是否在水槽前按住 F（阶段 3 由 A 的工位交互传入）。
    void update(float dt, bool washHeld);
    void update(float dt);  // 等价于 update(dt, false)：洗盘只在按住 F 时推进

    // 重开：所有盘回到净空盘，清空盘内内容、回收计时、洗盘进度与水槽占用。
    void reset();

    // ---- 三个约定调用里属于 C 的两个 ----

    // 装第一件：B 提供成品编号和盘号；C 检查盘子干净。
    // 成功才记下这一件，B 负责清空成品原来的位置；
    // 失败时本系统状态完全不变，B 那边的成品也保留，不能两边都留着同一份。
    // 双拼的流程：先 tryPlate 放第一件，再 tryAddItem 放第二件（顺序不限）。
    PlateResult tryPlate(PlateId id, FoodTag foodTag);

    // 往装菜盘里再加一件（双拼的第二件、半盘补料）。
    // 只有 Loaded 且件数未满时成功；Free 的盘请先用 tryPlate。
    // 成功/失败都不改变已有件；盘满返回 PlateFull。
    PlateResult tryAddItem(PlateId id, FoodTag foodTag);

    // 倒掉盘中菜：仅 Loaded 可用；清空内容并转为 Dirty（之后要洗）。
    // 用于五菜多单时装错菜/订单超时，避免盘被永久占住。位置由 A 决定。
    PlateResult tryDiscardDish(PlateId id);

    // 交单：A 传盘号；C 一次性结算后把原盘转入待回收。
    // 阶段 3 起，订单侧先用 itemCount()/item() 只读核对整盘内容，再调用本函数提交；
    // 本函数只负责“把盘内所有件一次性消耗、原盘进入回收计时”，不判断订单是否匹配。
    // 盘一旦离开 Loaded，第二次交单必然失败，天然满足“一次操作只结算一次”。
    // outFoodTag 返回第一件（单件菜就是它；双拼请交单前用 item() 取全）。
    PlateResult tryServe(PlateId id, FoodTag* outFoodTag);

    // ---- 水槽侧（阶段 3 由 A 的 SinkStation 交互包住这两个入口） ----

    // 从回收队列取一只脏盘放入空水槽：一次只能一只。
    PlateResult tryBeginWash(PlateId id);

    // 洗满 washDuration 后 E 取走 -> 净空盘。
    PlateResult tryFinishWash(PlateId id);

    // ---- 只读查询：给 A 和界面引用，画面照记录显示，不另造业务数据 ----

    // 注意：越界盘号会返回 Free / 0，调用前先 isValidId()，否则会把非法盘当成净空盘。
    bool isValidId(PlateId id) const;
    std::uint32_t plateCount() const;
    PlateState state(PlateId id) const;

    // 盘内件数与第 index 件（从 0 开始）。整盘核对用这两个：
    //   件数 = 订单要求件数，且逐件都能对上，才算这盘能交。
    // 越界盘号或越界下标返回 0。
    std::size_t itemCount(PlateId id) const;
    FoodTag item(PlateId id, std::size_t index) const;

    // 兼容接口：单件菜直接取第一件；双拼请用 itemCount()/item()。
    FoodTag foodTag(PlateId id) const;
    float returnTimer(PlateId id) const;
    float washProgress(PlateId id) const;
    PlateId sinkPlate() const;  // 当前在水槽里的盘，kInvalidPlateId 表示空

    float returnDelay() const;
    float washDuration() const;

    // 查一只净空盘；没有就返回 NoFreePlate，不打乱任何状态。
    // 注意：它不知道位置。已经拿在手里或放在桌上的盘也仍然是 Free，
    // 所以不能把它返回的盘号直接当成“从盘架发出去”——阶段 2 请配合 A 的位置记录，
    // 或者用下面的 canPickUp / pickFromRack。
    PlateResult findFreePlate(PlateId* outId) const;

    // ---- 阶段 2：领盘检查（位置仍由 A 维护，这里只判 C 这一半） ----

    // 这只盘现在能不能被领取：有效盘号且净空返回 Ok；
    // 越界返回 InvalidPlateId；装菜/待回收/脏/正在洗返回 PlateNotFree。
    // “还在不在盘架”由 A 的位置记录判断，本函数不代替它。
    PlateResult canPickUp(PlateId id) const;

    // 在 A 给出的“当前仍在盘架”的盘号列表里，挑第一只有效且净空的。
    // 因为候选列表只含盘架上的盘，已经在手里/桌上的盘不会出现在里面，
    // 所以不会重复发出同一盘号；列表为空或全不可用时返回 NoFreePlate。
    // rackPlateIds 由 A 的位置记录生成，C 不保存位置。
    PlateResult pickFromRack(const PlateId* rackPlateIds, std::size_t count, PlateId* outId) const;

    std::size_t countInState(PlateState state) const;

    // 总数 = 净空盘 + 装菜盘 + 待回收盘 + 脏盘 + 正在洗的盘。
    // 返回各状态之和，因此它同时是一条守恒校验：必须恒等于 plateCount()。
    std::size_t countAll() const;

    // 不变量：编号连续、总数守恒、水槽至多一只、正在洗的盘必须就是水槽那只，
    // 以及“件数与状态一致”：Loaded 必须有 1~kMaxItemsPerPlate 件且不含空编号，
    // 其它状态必须一件都没有。
    bool checkInvariants() const;

private:
    Plate* find(PlateId id);
    const Plate* find(PlateId id) const;

    std::vector<Plate> plates_;
    PlateId sinkPlate_ = kInvalidPlateId;
    float returnDelay_ = kReturnDelaySec;
    float washDuration_ = kWashDurationSec;
};

}  // namespace nmk

#endif  // NIGHTMARKETKITCHEN_PLATES_PLATESYSTEM_H
