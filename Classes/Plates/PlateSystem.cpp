// Classes/Plates/PlateSystem.cpp
// C 的盘子规则：状态迁移、回收计时、洗盘进度、总数守恒与不变量。
// 纯逻辑，不依赖 Cocos；A 的 GameScene 接入后由场景每帧传入 dt 和“是否按住 F”。

#include "PlateSystem.h"

namespace nmk {
namespace {

// dt 只接受 A 的本帧时间；负值、0 和 NaN 一律不推进（NaN 与任何数比较都为假，所以会落到 0）。
float sanitizeDelta(float dt) {
    return dt > 0.0f ? dt : 0.0f;
}

// 浮点累计到 3.0 这类阈值时留一点余量，避免 1.0f + 1.0f + 1.0f 的边界误差。
bool reached(float value, float target) {
    return value >= target - 1e-4f;
}

}  // namespace

const char* ToString(PlateResult result) {
    switch (result) {
        case PlateResult::Ok:               return "Ok";
        case PlateResult::InvalidPlateId:   return "InvalidPlateId";
        case PlateResult::PlateNotFree:     return "PlateNotFree";
        case PlateResult::NoFoodToPlate:    return "NoFoodToPlate";
        case PlateResult::PlateNotLoaded:   return "PlateNotLoaded";
        case PlateResult::PlateNotDirty:    return "PlateNotDirty";
        case PlateResult::PlateNotWashing:  return "PlateNotWashing";
        case PlateResult::SinkOccupied:     return "SinkOccupied";
        case PlateResult::WashNotFinished:  return "WashNotFinished";
        case PlateResult::PlateFull:        return "PlateFull";
        case PlateResult::NoFreePlate:      return "NoFreePlate";
    }
    return "Unknown";
}

const char* ToString(PlateState state) {
    switch (state) {
        case PlateState::Free:            return "Free";
        case PlateState::Loaded:          return "Loaded";
        case PlateState::AwaitingReturn:  return "AwaitingReturn";
        case PlateState::Dirty:           return "Dirty";
        case PlateState::Washing:         return "Washing";
    }
    return "Unknown";
}

PlateSystem::PlateSystem(std::uint32_t plateCount, float returnDelaySec, float washDurationSec)
    : returnDelay_(returnDelaySec > 0.0f ? returnDelaySec : kReturnDelaySec),
      washDuration_(washDurationSec > 0.0f ? washDurationSec : kWashDurationSec) {
    // 至少一只盘子；配置传 0 时退回默认 4 只，绝不静默变成“没有盘子”的死局。
    if (plateCount == 0) {
        plateCount = kPlateCount;
    }
    plates_.resize(plateCount);
    // 编号在创建时一次性分配，之后永不改变。
    for (std::uint32_t i = 0; i < plateCount; ++i) {
        plates_[i].id = i;
    }
    reset();
}

void PlateSystem::update(float dt, bool washHeld) {
    const float step = sanitizeDelta(dt);
    if (step <= 0.0f) {
        return;  // 暂停：回收计时与洗盘进度都不动
    }

    for (Plate& plate : plates_) {
        switch (plate.state) {
            case PlateState::AwaitingReturn:
                // 交单后待回收：到时变脏盘。
                plate.returnTimer -= step;
                if (plate.returnTimer <= 0.0f) {
                    plate.returnTimer = 0.0f;
                    plate.state = PlateState::Dirty;
                }
                break;

            case PlateState::Washing:
                // 只有按住 F 才推进；松开或离开只暂停，进度保留。
                if (washHeld && !reached(plate.washProgress, washDuration_)) {
                    plate.washProgress += step;
                    // === [本步新增：第五阶段] begin ===
                    // 与取盘使用同一误差门槛，让 HUD 也能显示洗净。
                    if (reached(plate.washProgress, washDuration_)) {
                        plate.washProgress = washDuration_;
                    }
                    // === [本步新增：第五阶段] end ===
                }
                break;

            default:
                break;
        }
    }
}

void PlateSystem::update(float dt) {
    update(dt, false);
}

void PlateSystem::reset() {
    for (Plate& plate : plates_) {
        plate.state = PlateState::Free;
        plate.items.clear();
        plate.returnTimer = 0.0f;
        plate.washProgress = 0.0f;
    }
    sinkPlate_ = kInvalidPlateId;
}

PlateResult PlateSystem::tryPlate(PlateId id, FoodTag foodTag) {
    Plate* plate = find(id);
    if (plate == nullptr) {
        return PlateResult::InvalidPlateId;
    }
    // 只有净空盘能放第一件；脏盘、装菜盘、正在洗、待回收一律拒绝，且不改状态。
    if (plate->state != PlateState::Free) {
        return PlateResult::PlateNotFree;
    }
    if (foodTag == FoodTag{}) {
        return PlateResult::NoFoodToPlate;
    }
    plate->state = PlateState::Loaded;
    plate->items.clear();
    plate->items.push_back(foodTag);
    plate->returnTimer = 0.0f;
    plate->washProgress = 0.0f;
    return PlateResult::Ok;
}

PlateResult PlateSystem::tryAddItem(PlateId id, FoodTag foodTag) {
    Plate* plate = find(id);
    if (plate == nullptr) {
        return PlateResult::InvalidPlateId;
    }
    // 只有已经装了东西的盘能继续加：净空盘请先用 tryPlate。
    if (plate->state != PlateState::Loaded) {
        return PlateResult::PlateNotLoaded;
    }
    if (foodTag == FoodTag{}) {
        return PlateResult::NoFoodToPlate;
    }
    if (plate->items.size() >= kMaxItemsPerPlate) {
        return PlateResult::PlateFull;  // 双拼两件已齐，第三件放不下
    }
    plate->items.push_back(foodTag);
    return PlateResult::Ok;
}

PlateResult PlateSystem::tryServe(PlateId id, FoodTag* outFoodTag) {
    Plate* plate = find(id);
    if (plate == nullptr) {
        return PlateResult::InvalidPlateId;
    }
    if (plate->state != PlateState::Loaded) {
        // 交过单的盘不再是 Loaded，因此同一盘无法重复得分。
        return PlateResult::PlateNotLoaded;
    }
    if (outFoodTag != nullptr) {
        *outFoodTag = plate->items.empty() ? FoodTag{} : plate->items.front();
    }
    plate->items.clear();  // 成功一次性消耗整盘（双拼两件一起算）
    plate->state = PlateState::AwaitingReturn;
    plate->returnTimer = returnDelay_;
    return PlateResult::Ok;
}

PlateResult PlateSystem::tryDiscardDish(PlateId id) {
    Plate* plate = find(id);
    if (plate == nullptr) {
        return PlateResult::InvalidPlateId;
    }
    if (plate->state != PlateState::Loaded) {
        return PlateResult::PlateNotLoaded;
    }
    plate->items.clear();
    plate->state = PlateState::Dirty;
    plate->returnTimer = 0.0f;
    plate->washProgress = 0.0f;
    return PlateResult::Ok;
}

PlateResult PlateSystem::tryBeginWash(PlateId id) {
    Plate* plate = find(id);
    if (plate == nullptr) {
        return PlateResult::InvalidPlateId;
    }
    // 先判这只盘本身，再判水槽：
    // 拿着净空盘站在已占用的水槽前，玩家该听到“这只盘不用洗”，而不是“水槽有人”。
    if (plate->state != PlateState::Dirty) {
        return PlateResult::PlateNotDirty;
    }
    if (sinkPlate_ != kInvalidPlateId) {
        return PlateResult::SinkOccupied;  // 一次只洗一只
    }
    plate->state = PlateState::Washing;
    plate->washProgress = 0.0f;
    sinkPlate_ = id;
    return PlateResult::Ok;
}

PlateResult PlateSystem::tryFinishWash(PlateId id) {
    Plate* plate = find(id);
    if (plate == nullptr) {
        return PlateResult::InvalidPlateId;
    }
    // 必须正是水槽里那一只：状态对但水槽记录不符时一律拒绝，避免不变量被破坏后静默通过。
    if (plate->state != PlateState::Washing || sinkPlate_ != id) {
        return PlateResult::PlateNotWashing;
    }
    if (!reached(plate->washProgress, washDuration_)) {
        return PlateResult::WashNotFinished;  // 没洗满不能取走
    }
    plate->state = PlateState::Free;
    plate->items.clear();
    plate->returnTimer = 0.0f;
    plate->washProgress = 0.0f;
    sinkPlate_ = kInvalidPlateId;
    return PlateResult::Ok;
}

bool PlateSystem::isValidId(PlateId id) const {
    return id < plates_.size();
}

std::uint32_t PlateSystem::plateCount() const {
    return static_cast<std::uint32_t>(plates_.size());
}

PlateState PlateSystem::state(PlateId id) const {
    const Plate* plate = find(id);
    return plate != nullptr ? plate->state : PlateState::Free;
}

std::size_t PlateSystem::itemCount(PlateId id) const {
    const Plate* plate = find(id);
    return plate != nullptr ? plate->items.size() : 0u;
}

FoodTag PlateSystem::item(PlateId id, std::size_t index) const {
    const Plate* plate = find(id);
    if (plate == nullptr || index >= plate->items.size()) {
        return FoodTag{};
    }
    return plate->items[index];
}

FoodTag PlateSystem::foodTag(PlateId id) const {
    const Plate* plate = find(id);
    if (plate == nullptr || plate->items.empty()) {
        return FoodTag{};
    }
    return plate->items.front();
}

float PlateSystem::returnTimer(PlateId id) const {
    const Plate* plate = find(id);
    return plate != nullptr ? plate->returnTimer : 0.0f;
}

float PlateSystem::washProgress(PlateId id) const {
    const Plate* plate = find(id);
    return plate != nullptr ? plate->washProgress : 0.0f;
}

PlateId PlateSystem::sinkPlate() const {
    return sinkPlate_;
}

float PlateSystem::returnDelay() const {
    return returnDelay_;
}

float PlateSystem::washDuration() const {
    return washDuration_;
}

PlateResult PlateSystem::findFreePlate(PlateId* outId) const {
    for (const Plate& plate : plates_) {
        if (plate.state == PlateState::Free) {
            if (outId != nullptr) {
                *outId = plate.id;
            }
            return PlateResult::Ok;
        }
    }
    return PlateResult::NoFreePlate;
}

PlateResult PlateSystem::canPickUp(PlateId id) const {
    if (!isValidId(id)) {
        return PlateResult::InvalidPlateId;
    }
    // 只看“干净且空”，不看位置：盘可能已被玩家拿在手里或放在桌上。
    return plates_[id].state == PlateState::Free ? PlateResult::Ok : PlateResult::PlateNotFree;
}

PlateResult PlateSystem::pickFromRack(const PlateId* rackPlateIds, std::size_t count, PlateId* outId) const {
    if (rackPlateIds == nullptr || count == 0) {
        return PlateResult::NoFreePlate;  // 盘架上没有候选，等于没有可发的盘
    }
    for (std::size_t i = 0; i < count; ++i) {
        const PlateId id = rackPlateIds[i];
        // 候选由 A 的位置记录生成，仍要防越界和“候选里混进了不干净的盘”。
        if (canPickUp(id) == PlateResult::Ok) {
            if (outId != nullptr) {
                *outId = id;
            }
            return PlateResult::Ok;
        }
    }
    return PlateResult::NoFreePlate;
}

std::size_t PlateSystem::countInState(PlateState state) const {
    std::size_t count = 0;
    for (const Plate& plate : plates_) {
        if (plate.state == state) {
            ++count;
        }
    }
    return count;
}

std::size_t PlateSystem::countAll() const {
    // 五个状态互不重复，所以这个和就是“总数”，同时验证统计里没丢盘子。
    return countInState(PlateState::Free) +
           countInState(PlateState::Loaded) +
           countInState(PlateState::AwaitingReturn) +
           countInState(PlateState::Dirty) +
           countInState(PlateState::Washing);
}

bool PlateSystem::checkInvariants() const {
    if (countAll() != plates_.size()) {
        return false;  // 总数守恒被破坏
    }

    for (std::size_t i = 0; i < plates_.size(); ++i) {
        const Plate& plate = plates_[i];
        if (plate.id != static_cast<PlateId>(i)) {
            return false;  // 编号必须固定且连续
        }
        if (plate.state == PlateState::Washing && plate.id != sinkPlate_) {
            return false;  // 正在洗的盘必须就是水槽里那只
        }
        // 件数与状态必须一致：Loaded 有 1~上限件且不含空编号，其它状态一件都没有。
        if (plate.state == PlateState::Loaded) {
            if (plate.items.empty() || plate.items.size() > kMaxItemsPerPlate) {
                return false;
            }
            for (std::size_t k = 0; k < plate.items.size(); ++k) {
                if (plate.items[k] == FoodTag{}) {
                    return false;
                }
            }
        } else if (!plate.items.empty()) {
            return false;
        }
    }

    if (sinkPlate_ != kInvalidPlateId) {
        const Plate* sink = find(sinkPlate_);
        if (sink == nullptr || sink->state != PlateState::Washing) {
            return false;
        }
        if (countInState(PlateState::Washing) > 1) {
            return false;  // 一次只能洗一只
        }
    } else if (countInState(PlateState::Washing) != 0) {
        return false;
    }

    return true;
}

Plate* PlateSystem::find(PlateId id) {
    if (!isValidId(id)) {
        return nullptr;
    }
    return &plates_[id];
}

const Plate* PlateSystem::find(PlateId id) const {
    if (!isValidId(id)) {
        return nullptr;
    }
    return &plates_[id];
}

}  // namespace nmk
