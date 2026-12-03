// Classes/Plates/PlateSelfCheck.cpp
// 覆盖第 15 页 C2 的验收路径：4 只盘全部走完 装菜 -> 交单 -> 回收 -> 洗盘 -> 再用，
// 另外验证每一条“拒绝且原状保留”、“总数恒为 N”，以及数量确实是参数（2 只也自洽）。

#include "PlateSelfCheck.h"

#include <cmath>
#include <cstdio>

#include "PlateSystem.h"

namespace nmk {
namespace {

int g_failures = 0;

void check(bool condition, const char* what) {
    if (condition) {
        std::printf("[PASS] %s\n", what);
    } else {
        std::printf("[FAIL] %s\n", what);
        ++g_failures;
    }
}

bool nearlyEqual(float a, float b) {
    return std::fabs(a - b) < 1e-3f;
}

// 总数守恒是一条随时都要成立的不变量，所有关键步骤后都查一次。
void checkTotal(PlateSystem& plates, const char* step) {
    char label[160];
    std::snprintf(label, sizeof(label), "%s: total stays %u", step,
                  static_cast<unsigned>(plates.plateCount()));
    check(plates.countAll() == plates.plateCount() && plates.checkInvariants(), label);
}

}  // namespace

bool RunPlateSelfCheck() {
    g_failures = 0;

    // ---- 1. 初始：默认 4 只净空盘 ----
    PlateSystem plates;  // 默认 kPlateCount = 4
    check(plates.plateCount() == kPlateCount, "case1 default plate count is 4");
    check(plates.countInState(PlateState::Free) == kPlateCount, "case1 all 4 plates free");
    check(plates.tryPlate(0, kEmptyFoodTag) == PlateResult::NoFoodToPlate,
          "case1 empty food tag is refused");
    check(plates.state(0) == PlateState::Free, "case1 refused plating leaves plate free");
    checkTotal(plates, "case1 start");

    // ---- 2. 装菜：4 只全装完就没有净盘；重复装、越界盘号都拒绝 ----
    for (PlateId id = 0; id < kPlateCount; ++id) {
        check(plates.tryPlate(id, 101 + id) == PlateResult::Ok, "case2 plate loaded");
    }
    check(plates.countInState(PlateState::Loaded) == kPlateCount, "case2 four loaded plates");
    check(plates.countInState(PlateState::Free) == 0u, "case2 no free plate left");
    check(plates.tryPlate(0, 999) == PlateResult::PlateNotFree,
          "case2 reloading a loaded plate is refused");
    check(plates.tryPlate(kPlateCount, 999) == PlateResult::InvalidPlateId,
          "case2 plate id beyond the last plate is refused");
    PlateId freeId = kInvalidPlateId;
    check(plates.findFreePlate(&freeId) == PlateResult::NoFreePlate,
          "case2 findFreePlate reports NoFreePlate");
    checkTotal(plates, "case2 after plating");

    // ---- 3. 交单：读出内容、只消耗菜、同一盘不能再结算 ----
    FoodTag served = kEmptyFoodTag;
    check(plates.tryServe(0, &served) == PlateResult::Ok && served == 101,
          "case3 serving plate 0 returns food 101");
    check(plates.state(0) == PlateState::AwaitingReturn, "case3 plate 0 awaits return");
    check(plates.foodTag(0) == kEmptyFoodTag, "case3 food consumed, tag cleared");
    check(plates.tryServe(0, &served) == PlateResult::PlateNotLoaded,
          "case3 same plate cannot score twice");
    check(plates.tryPlate(0, 103) == PlateResult::PlateNotFree,
          "case3 awaiting plate cannot take food");
    for (PlateId id = 1; id < kPlateCount; ++id) {
        check(plates.tryServe(id, &served) == PlateResult::Ok && served == 101 + id,
              "case3 remaining plate served with its own food");
    }
    check(plates.countInState(PlateState::AwaitingReturn) == kPlateCount,
          "case3 return queue holds all N plates");
    checkTotal(plates, "case3 after serving");

    // ---- 4. 回收计时 3 秒：不足 3 秒仍是待回收，够 3 秒变脏盘 ----
    plates.update(2.9f, false);
    check(plates.countInState(PlateState::AwaitingReturn) == kPlateCount,
          "case4 2.9s is not yet dirty");
    plates.update(0.2f, false);
    check(plates.countInState(PlateState::Dirty) == kPlateCount, "case4 3.1s becomes dirty");
    check(plates.tryPlate(0, 104) == PlateResult::PlateNotFree,
          "case4 dirty plate cannot take food");
    checkTotal(plates, "case4 after return delay");

    // ---- 5. 水槽一次只能一只；没洗满不能取走 ----
    check(plates.tryBeginWash(0) == PlateResult::Ok, "case5 dirty plate 0 into sink");
    check(plates.sinkPlate() == 0, "case5 sink reports plate 0");
    check(plates.tryBeginWash(1) == PlateResult::SinkOccupied,
          "case5 second plate refused: sink occupied");
    check(plates.tryPlate(0, 105) == PlateResult::PlateNotFree,
          "case5 washing plate cannot take food");
    check(plates.countInState(PlateState::Washing) == 1u &&
              plates.countInState(PlateState::Dirty) == kPlateCount - 1,
          "case5 one washing and the rest dirty");
    check(plates.tryFinishWash(0) == PlateResult::WashNotFinished,
          "case5 cannot take an unfinished plate");
    checkTotal(plates, "case5 during washing");

    // ---- 6. 按住 F 才推进；松开只暂停，进度保留 ----
    plates.update(2.0f, true);
    check(nearlyEqual(plates.washProgress(0), 2.0f), "case6 progress 2.0s after holding F");
    plates.update(0.5f, false);
    check(nearlyEqual(plates.washProgress(0), 2.0f), "case6 progress kept when released");
    plates.update(1.0f, true);
    check(nearlyEqual(plates.washProgress(0), kWashDurationSec),
          "case6 progress reaches wash duration");
    check(plates.tryFinishWash(0) == PlateResult::Ok, "case6 finished plate leaves sink");
    check(plates.state(0) == PlateState::Free, "case6 washed plate is free again");
    check(plates.sinkPlate() == kInvalidPlateId, "case6 sink is empty again");
    check(plates.countInState(PlateState::Free) == 1u &&
              plates.countInState(PlateState::Dirty) == kPlateCount - 1,
          "case6 one free and the rest dirty");
    checkTotal(plates, "case6 after first wash");

    // ---- 7. 再洗一只，两只盘子重新可用 ----
    check(plates.tryBeginWash(1) == PlateResult::Ok, "case7 second dirty plate into sink");
    plates.update(3.0f, true);
    check(plates.tryFinishWash(1) == PlateResult::Ok, "case7 second plate finished");
    check(plates.countInState(PlateState::Free) == 2u, "case7 two plates free again");
    check(plates.findFreePlate(&freeId) == PlateResult::Ok && freeId == 0,
          "case7 findFreePlate returns plate 0");
    checkTotal(plates, "case7 after second wash");

    // ---- 8. 暂停：dt 为 0 时回收计时冻结 ----
    check(plates.tryPlate(0, 201) == PlateResult::Ok, "case8 plate 0 loaded again");
    check(plates.tryServe(0, &served) == PlateResult::Ok && served == 201,
          "case8 plate 0 served again");
    plates.update(0.0f, false);
    check(plates.state(0) == PlateState::AwaitingReturn && nearlyEqual(plates.returnTimer(0), kReturnDelaySec),
          "case8 paused: return timer frozen at 3.0s");
    plates.update(1.0f, false);
    check(nearlyEqual(plates.returnTimer(0), 2.0f), "case8 resume: return timer 2.0s");
    checkTotal(plates, "case8 after pause test");

    // ---- 9. 重开：重建初始盘数、状态、计时和进度 ----
    plates.reset();
    check(plates.plateCount() == kPlateCount, "case9 reset keeps plate count 4");
    check(plates.countInState(PlateState::Free) == kPlateCount, "case9 reset: all plates free");
    check(plates.sinkPlate() == kInvalidPlateId, "case9 reset: sink cleared");
    check(nearlyEqual(plates.washProgress(0), 0.0f) &&
              nearlyEqual(plates.returnTimer(0), 0.0f),
          "case9 reset: timers cleared");
    checkTotal(plates, "case9 after reset");

    // ---- 10. 数量是参数：文档原型 2 只也自洽 ----
    PlateSystem prototype(kPrototypePlateCount);
    check(prototype.plateCount() == kPrototypePlateCount, "case10 prototype count is 2");
    check(prototype.countInState(PlateState::Free) == kPrototypePlateCount,
          "case10 prototype all free");
    check(prototype.tryPlate(0, 301) == PlateResult::Ok &&
              prototype.tryPlate(1, 302) == PlateResult::Ok,
          "case10 prototype both plates loaded");
    check(prototype.countInState(PlateState::Free) == 0u,
          "case10 prototype runs out of clean plates");
    FoodTag protoServed = kEmptyFoodTag;
    check(prototype.tryServe(0, &protoServed) == PlateResult::Ok &&
              prototype.tryServe(1, &protoServed) == PlateResult::Ok,
          "case10 prototype both served");
    prototype.update(kReturnDelaySec + 0.1f, false);
    check(prototype.countInState(PlateState::Dirty) == kPrototypePlateCount,
          "case10 prototype both dirty");
    checkTotal(prototype, "case10 prototype");

    // ---- 11. 非法盘数 0 退回规定的 4 只，不会变成死局 ----
    PlateSystem zero(0);
    check(zero.plateCount() == kPlateCount, "case11 zero count falls back to 4");
    check(zero.countInState(PlateState::Free) == kPlateCount, "case11 fallback all free");
    checkTotal(zero, "case11 fallback");

    if (g_failures == 0) {
        std::printf("SELFCHECK PASS\n");
        return true;
    }

    std::printf("SELFCHECK FAIL: %d case(s) failed\n", g_failures);
    return false;
}

}  // namespace nmk
