// Classes/Plates/PlateSystem.cpp
// C 第一项任务：盘子数量和状态规则。


#include "PlateSystem.h"

namespace nmk {
namespace {

// dt 只接受 A 的本帧时间；负值或暂停时的 0 一律不推进。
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

PlateSystem::PlateSystem(std::uint32_t plateCount) {
    // 至少一只盘子；给 0 时退回本组规定的 4 只，绝不静默变成“没有盘子”的死局。
    if (plateCount == 0) {
        plateCount = kPlateCount;
    }
    plates_.resize(plateCount);
    // 编号在创建时一次性分配，之后永不改变（第 12 页“编号保持不变”）。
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
                // 交单后待回收：到时变脏盘（第 12 页）。
                plate.returnTimer -= step;
                if (plate.returnTimer <= 0.0f) {
                    plate.returnTimer = 0.0f;
                    plate.state = PlateState::Dirty;
                }
                break;

            case PlateState::Washing:
                // 只有按住 F 才推进；松开或离开只暂停，进度保留（第 12 页）。
                if (washHeld && !reached(plate.washProgress, kWashDurationSec)) {
                    plate.washProgress += step;
                    if (plate.washProgress > kWashDurationSec) {
                        plate.washProgress = kWashDurationSec;
                    }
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
        plate.foodTag = kEmptyFoodTag;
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
    // 只有净空盘能装菜；脏盘、装菜盘、正在洗、待回收一律拒绝，且不改状态。
    if (plate->state != PlateState::Free) {
        return PlateResult::PlateNotFree;
    }
    if (foodTag == kEmptyFoodTag) {
        return PlateResult::NoFoodToPlate;
    }
    plate->state = PlateState::Loaded;
    plate->foodTag = foodTag;
    plate->returnTimer = 0.0f;
    plate->washProgress = 0.0f;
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
        *outFoodTag = plate->foodTag;
    }
    plate->foodTag = kEmptyFoodTag;  // 成功只消耗菜
    plate->state = PlateState::AwaitingReturn;
    plate->returnTimer = kReturnDelaySec;
    return PlateResult::Ok;
}

PlateResult PlateSystem::tryBeginWash(PlateId id) {
    Plate* plate = find(id);
    if (plate == nullptr) {
        return PlateResult::InvalidPlateId;
    }
    if (sinkPlate_ != kInvalidPlateId) {
        return PlateResult::SinkOccupied;  // 一次只洗一只
    }
    if (plate->state != PlateState::Dirty) {
        return PlateResult::PlateNotDirty;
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
    if (plate->state != PlateState::Washing) {
        return PlateResult::PlateNotWashing;
    }
    if (!reached(plate->washProgress, kWashDurationSec)) {
        return PlateResult::WashNotFinished;  // 没洗满不能取走
    }
    plate->state = PlateState::Free;
    plate->foodTag = kEmptyFoodTag;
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

FoodTag PlateSystem::foodTag(PlateId id) const {
    const Plate* plate = find(id);
    return plate != nullptr ? plate->foodTag : kEmptyFoodTag;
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