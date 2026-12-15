// Classes/Plates/PlateSelfCheck.cpp
// 阶段 1 的验收自检：固定盘数、回收、洗盘、重置四条主线，
// 加上“失败一律原状保留”“总数恒等于 N”“盘数由关卡配置”“时长由关卡配置”。
// 另外覆盖双拼：同一只盘逐件加入、两件齐才算装完、交单时两件一起消耗
// （这是 B 在 PR 里提的问题：一盘只能装一件的话，双拼就放不下第二件）。
// 阶段 2 追加领盘检查：canPickUp 与 pickFromRack，证明“净空 ≠ 还在盘架”。
//
// 依据：最终要求/夜市游戏_六阶段小组协作任务单.pdf 阶段 1（C：实际运行固定盘数、回收、洗盘、重置检查）
//      最终要求/双地图设计与三人分工(1).pdf 第 6 页（固定数量的盘与洗盘、加熟菜/退回/洗净）
//
// 用法（阶段 1）：A 在 GameScene::init() 里加一行 nmk::RunPlateSelfCheck()，
// 全部通过时打印 SELFCHECK PASS 并返回 true，任何一条失败都会打印 [FAIL] 并返回 false。

#include "PlateSelfCheck.h"

#include <cmath>
#include <cstdio>

#include "PlateSystem.h"

namespace nmk {
namespace {

int g_failures = 0;
int g_checks = 0;

void check(bool condition, const char* what) {
    ++g_checks;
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
    g_checks = 0;

    // ---- 1. 初始：默认 4 只净空盘，水槽空，默认时长 3 秒 ----
    PlateSystem plates;
    check(plates.plateCount() == kPlateCount, "case1 default plate count is 4");
    check(nearlyEqual(plates.returnDelay(), kReturnDelaySec), "case1 default return delay is 3s");
    check(nearlyEqual(plates.washDuration(), kWashDurationSec), "case1 default wash duration is 3s");
    check(plates.countInState(PlateState::Free) == kPlateCount, "case1 all 4 plates free");
    check(plates.sinkPlate() == kInvalidPlateId, "case1 sink starts empty");
    check(plates.checkInvariants(), "case1 invariants hold at start");
    check(plates.tryPlate(0, FoodTag{}) == PlateResult::NoFoodToPlate,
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
    check(plates.state(0) == PlateState::Loaded && plates.foodTag(0) == 101,
          "case2 refused reload keeps the original dish");
    check(plates.tryPlate(kPlateCount, 999) == PlateResult::InvalidPlateId,
          "case2 plate id beyond the last plate is refused");
    PlateId freeId = kInvalidPlateId;
    check(plates.findFreePlate(&freeId) == PlateResult::NoFreePlate,
          "case2 findFreePlate reports NoFreePlate");
    check(plates.findFreePlate(nullptr) == PlateResult::NoFreePlate,
          "case2 findFreePlate tolerates a null out pointer");
    checkTotal(plates, "case2 after plating");

    // ---- 3. 交单：读出内容、只消耗菜、同一盘不能再结算 ----
    FoodTag served = FoodTag{};
    check(plates.tryServe(0, &served) == PlateResult::Ok && served == 101,
          "case3 serving plate 0 returns food 101");
    check(plates.state(0) == PlateState::AwaitingReturn, "case3 plate 0 awaits return");
    check(plates.foodTag(0) == FoodTag{}, "case3 food consumed, tag cleared");
    check(plates.tryServe(0, &served) == PlateResult::PlateNotLoaded,
          "case3 same plate cannot score twice");
    check(plates.tryServe(0, nullptr) == PlateResult::PlateNotLoaded,
          "case3 second serve without an out pointer is still refused");
    check(plates.tryPlate(0, 103) == PlateResult::PlateNotFree,
          "case3 awaiting plate cannot take food");
    check(plates.tryServe(1, nullptr) == PlateResult::Ok,
          "case3 serving without an out pointer is allowed");
    check(plates.tryServe(2, &served) == PlateResult::Ok && served == 103,
          "case3 plate 2 returns its own food");
    check(plates.tryServe(3, &served) == PlateResult::Ok && served == 104,
          "case3 plate 3 returns its own food");
    check(plates.countInState(PlateState::AwaitingReturn) == kPlateCount,
          "case3 return queue holds all N plates");
    checkTotal(plates, "case3 after serving");

    // ---- 4. 回收计时：不足 3 秒仍是待回收，够 3 秒变脏盘 ----
    plates.update(2.9f, false);
    check(plates.countInState(PlateState::AwaitingReturn) == kPlateCount,
          "case4 2.9s is not yet dirty");
    plates.update(0.2f, false);
    check(plates.countInState(PlateState::Dirty) == kPlateCount, "case4 3.1s becomes dirty");
    check(nearlyEqual(plates.returnTimer(0), 0.0f), "case4 dirty plate has no return timer");
    check(plates.tryPlate(0, 104) == PlateResult::PlateNotFree,
          "case4 dirty plate cannot take food");
    checkTotal(plates, "case4 after return delay");

    // ---- 5. 水槽一次只能一只；没洗满不能取走 ----
    check(plates.tryBeginWash(0) == PlateResult::Ok, "case5 dirty plate 0 into sink");
    check(plates.sinkPlate() == 0, "case5 sink reports plate 0");
    check(plates.tryBeginWash(1) == PlateResult::SinkOccupied,
          "case5 second plate refused: sink occupied");
    check(plates.tryBeginWash(0) == PlateResult::PlateNotDirty,
          "case5 the plate already washing is not dirty");
    check(plates.tryBeginWash(kPlateCount) == PlateResult::InvalidPlateId,
          "case5 sink refuses an id beyond the last plate");
    check(plates.tryPlate(0, 105) == PlateResult::PlateNotFree,
          "case5 washing plate cannot take food");
    check(plates.countInState(PlateState::Washing) == 1u &&
              plates.countInState(PlateState::Dirty) == kPlateCount - 1,
          "case5 one washing and the rest dirty");
    check(plates.tryFinishWash(0) == PlateResult::WashNotFinished,
          "case5 cannot take an unfinished plate");
    check(plates.tryFinishWash(1) == PlateResult::PlateNotWashing,
          "case5 a dirty plate is not washing");
    check(plates.tryFinishWash(kPlateCount) == PlateResult::InvalidPlateId,
          "case5 wash finish refuses an id beyond the last plate");
    checkTotal(plates, "case5 during washing");

    // ---- 6. 按住 F 才推进；松开、暂停只暂停，进度保留 ----
    plates.update(2.0f, true);
    check(nearlyEqual(plates.washProgress(0), 2.0f), "case6 progress 2.0s after holding F");
    plates.update(0.5f, false);
    check(nearlyEqual(plates.washProgress(0), 2.0f), "case6 progress kept when released");
    plates.update(0.0f, true);
    check(nearlyEqual(plates.washProgress(0), 2.0f), "case6 paused dt=0 does not advance washing");
    check(plates.tryFinishWash(0) == PlateResult::WashNotFinished,
          "case6 2.0s of washing is not enough");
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
    plates.update(kWashDurationSec, true);
    check(plates.tryFinishWash(1) == PlateResult::Ok, "case7 second plate finished");
    check(plates.countInState(PlateState::Free) == 2u, "case7 two plates free again");
    check(plates.findFreePlate(&freeId) == PlateResult::Ok && freeId == 0,
          "case7 findFreePlate returns plate 0");
    checkTotal(plates, "case7 after second wash");

    // ---- 8. 暂停：回收计时与洗盘进度都冻结 ----
    check(plates.tryPlate(0, 201) == PlateResult::Ok, "case8 plate 0 loaded again");
    check(plates.tryServe(0, &served) == PlateResult::Ok && served == 201,
          "case8 plate 0 served again");
    plates.update(0.0f, false);
    check(plates.state(0) == PlateState::AwaitingReturn &&
              nearlyEqual(plates.returnTimer(0), kReturnDelaySec),
          "case8 paused: return timer frozen at 3.0s");
    plates.update(1.0f, false);
    check(nearlyEqual(plates.returnTimer(0), kReturnDelaySec - 1.0f),
          "case8 resume: return timer 2.0s");
    check(plates.tryBeginWash(2) == PlateResult::Ok, "case8 dirty plate 2 into sink");
    plates.update(1.0f, true);
    check(nearlyEqual(plates.washProgress(2), 1.0f), "case8 washing progressed 1.0s");
    plates.update(0.0f, true);
    check(nearlyEqual(plates.washProgress(2), 1.0f),
          "case8 paused while holding F: wash progress frozen");
    checkTotal(plates, "case8 after pause test");

    // ---- 9. 重开：正在洗和待回收的盘都回到净空盘 ----
    plates.reset();
    check(plates.plateCount() == kPlateCount, "case9 reset keeps plate count 4");
    check(plates.countInState(PlateState::Free) == kPlateCount, "case9 reset: all plates free");
    check(plates.sinkPlate() == kInvalidPlateId, "case9 reset: sink cleared");
    check(nearlyEqual(plates.washProgress(2), 0.0f) &&
              nearlyEqual(plates.returnTimer(0), 0.0f),
          "case9 reset: timers and wash progress cleared");
    check(plates.foodTag(0) == FoodTag{}, "case9 reset: plate content cleared");
    checkTotal(plates, "case9 after reset");
    check(plates.tryPlate(0, 301) == PlateResult::Ok &&
              plates.tryServe(0, &served) == PlateResult::Ok && served == 301,
          "case9 reset object is immediately usable again");
    checkTotal(plates, "case9 after reuse");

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
    FoodTag protoServed = FoodTag{};
    check(prototype.tryServe(0, &protoServed) == PlateResult::Ok &&
              prototype.tryServe(1, &protoServed) == PlateResult::Ok,
          "case10 prototype both served");
    prototype.update(kReturnDelaySec + 0.1f, false);
    check(prototype.countInState(PlateState::Dirty) == kPrototypePlateCount,
          "case10 prototype both dirty");
    checkTotal(prototype, "case10 prototype");

    // ---- 11. 非法盘数 0 退回默认 4 只，不会变成死局 ----
    PlateSystem zero(0);
    check(zero.plateCount() == kPlateCount, "case11 zero count falls back to 4");
    check(zero.countInState(PlateState::Free) == kPlateCount, "case11 fallback all free");
    checkTotal(zero, "case11 fallback");

    // ---- 12. 盘数由关卡配置：第一关 4、第二关 5，多给一只也能自洽 ----
    PlateSystem levelTwo(5);
    check(levelTwo.plateCount() == 5u, "case12 level two uses 5 plates");
    check(levelTwo.countInState(PlateState::Free) == 5u, "case12 level two all free");
    for (PlateId id = 0; id < 5; ++id) {
        check(levelTwo.tryPlate(id, 400 + id) == PlateResult::Ok,
              "case12 level two plate loaded");
    }
    check(levelTwo.countInState(PlateState::Free) == 0u,
          "case12 level two runs out of clean plates");
    check(levelTwo.findFreePlate(&freeId) == PlateResult::NoFreePlate,
          "case12 level two reports NoFreePlate");
    check(levelTwo.tryServe(0, nullptr) == PlateResult::Ok,
          "case12 level two plate 0 served");
    check(levelTwo.countInState(PlateState::AwaitingReturn) == 1u &&
              levelTwo.countInState(PlateState::Loaded) == 4u,
          "case12 level two counts stay exact");
    checkTotal(levelTwo, "case12 level two");

    // ---- 13. 时长由关卡配置：回收 1 秒、洗盘 5 秒 ----
    PlateSystem quick(2, 1.0f, 5.0f);
    check(nearlyEqual(quick.returnDelay(), 1.0f), "case13 custom return delay is 1s");
    check(nearlyEqual(quick.washDuration(), 5.0f), "case13 custom wash duration is 5s");
    check(quick.tryPlate(0, 401) == PlateResult::Ok &&
              quick.tryServe(0, &served) == PlateResult::Ok && served == 401,
          "case13 plate served under custom timings");
    quick.update(0.9f, false);
    check(quick.state(0) == PlateState::AwaitingReturn, "case13 0.9s is not yet dirty");
    quick.update(0.2f, false);
    check(quick.state(0) == PlateState::Dirty, "case13 1.1s becomes dirty");
    check(quick.tryBeginWash(0) == PlateResult::Ok, "case13 plate into sink");
    quick.update(4.9f, true);
    check(quick.tryFinishWash(0) == PlateResult::WashNotFinished,
          "case13 4.9s of a 5s wash is not enough");
    quick.update(0.2f, true);
    check(quick.tryFinishWash(0) == PlateResult::Ok, "case13 5.1s finishes the wash");
    checkTotal(quick, "case13 custom timings");

    // ---- 14. 时长传 0 或负数时退回默认值，不会出现“瞬间洗完” ----
    PlateSystem badTiming(2, -1.0f, 0.0f);
    check(nearlyEqual(badTiming.returnDelay(), kReturnDelaySec) &&
              nearlyEqual(badTiming.washDuration(), kWashDurationSec),
          "case14 invalid timings fall back to 3s/3s");

    // ---- 15. 非法调用全覆盖：每种错都返回原因，且状态不变 ----
    PlateSystem edge;
    check(edge.tryBeginWash(0) == PlateResult::PlateNotDirty,
          "case15 a free plate cannot enter the sink");
    check(edge.tryFinishWash(0) == PlateResult::PlateNotWashing,
          "case15 a free plate cannot leave the sink");
    check(edge.tryPlate(0, 501) == PlateResult::Ok, "case15 plate loaded for edge tests");
    check(edge.tryBeginWash(0) == PlateResult::PlateNotDirty,
          "case15 a loaded plate cannot enter the sink");
    check(edge.tryServe(0, nullptr) == PlateResult::Ok, "case15 loaded plate served");
    check(edge.tryBeginWash(0) == PlateResult::PlateNotDirty,
          "case15 an awaiting plate cannot enter the sink");
    check(edge.tryFinishWash(0) == PlateResult::PlateNotWashing,
          "case15 an awaiting plate cannot leave the sink");
    check(edge.tryServe(kPlateCount, nullptr) == PlateResult::InvalidPlateId,
          "case15 serving an id beyond the last plate is refused");
    check(edge.tryBeginWash(kPlateCount) == PlateResult::InvalidPlateId,
          "case15 washing an id beyond the last plate is refused");
    check(edge.tryFinishWash(kPlateCount) == PlateResult::InvalidPlateId,
          "case15 finishing an id beyond the last plate is refused");
    check(edge.tryPlate(kPlateCount, 502) == PlateResult::InvalidPlateId,
          "case15 plating an id beyond the last plate is refused");
    check(edge.isValidId(0) && !edge.isValidId(kPlateCount),
          "case15 isValidId separates real ids from out-of-range ids");
    edge.update(kReturnDelaySec + 0.05f, false);
    check(edge.state(0) == PlateState::Dirty, "case15 served plate becomes dirty");
    check(edge.tryBeginWash(0) == PlateResult::Ok, "case15 dirty plate into sink for edge tests");
    check(edge.tryPlate(0, 502) == PlateResult::PlateNotFree,
          "case15 a washing plate cannot be plated");
    check(edge.tryFinishWash(0) == PlateResult::WashNotFinished,
          "case15 a washing plate with no progress cannot be taken");
    checkTotal(edge, "case15 edge calls");

    // ---- 16. 同一只盘用两轮：交付、回收、洗净、再用，编号和总数都不变 ----
    PlateSystem reuse(1);
    check(reuse.plateCount() == 1u, "case16 single plate system");
    for (int round = 0; round < 2; ++round) {
        char label[128];
        const FoodTag dish = static_cast<FoodTag>(601 + round);
        std::snprintf(label, sizeof(label), "case16 round %d: plate loaded", round + 1);
        check(reuse.tryPlate(0, dish) == PlateResult::Ok, label);
        std::snprintf(label, sizeof(label), "case16 round %d: plate served with dish %u",
                      round + 1, static_cast<unsigned>(dish));
        check(reuse.tryServe(0, &served) == PlateResult::Ok && served == dish, label);
        std::snprintf(label, sizeof(label), "case16 round %d: served plate awaits return",
                      round + 1);
        check(reuse.state(0) == PlateState::AwaitingReturn, label);
        reuse.update(reuse.returnDelay() + 0.05f, false);
        std::snprintf(label, sizeof(label), "case16 round %d: plate becomes dirty", round + 1);
        check(reuse.state(0) == PlateState::Dirty, label);
        std::snprintf(label, sizeof(label), "case16 round %d: plate into sink", round + 1);
        check(reuse.tryBeginWash(0) == PlateResult::Ok, label);
        reuse.update(reuse.washDuration() + 0.05f, true);
        std::snprintf(label, sizeof(label), "case16 round %d: wash finished", round + 1);
        check(reuse.tryFinishWash(0) == PlateResult::Ok, label);
        std::snprintf(label, sizeof(label), "case16 round %d: plate free again", round + 1);
        check(reuse.state(0) == PlateState::Free, label);
        checkTotal(reuse, "case16 round");
    }

    // ---- 17. 负 dt 与 NaN 不推进任何计时（A 暂停时传 0，写错也不至于跳秒） ----
    PlateSystem paused;
    check(paused.tryPlate(0, 701) == PlateResult::Ok &&
              paused.tryServe(0, &served) == PlateResult::Ok,
          "case17 plate served before pause test");
    paused.update(-5.0f, false);
    check(paused.state(0) == PlateState::AwaitingReturn &&
              nearlyEqual(paused.returnTimer(0), kReturnDelaySec),
          "case17 negative dt does not advance the return timer");
    paused.update(std::nanf(""), false);
    check(nearlyEqual(paused.returnTimer(0), kReturnDelaySec),
          "case17 NaN dt does not advance the return timer");
    checkTotal(paused, "case17 pause safety");

    // ---- 18. 双拼：同一只盘逐件加入，两件齐才算装完，交单时一起消耗 ----
    PlateSystem combo(2);
    check(combo.tryAddItem(0, 801) == PlateResult::PlateNotLoaded,
          "case18 a free plate cannot take an extra item");
    check(combo.tryPlate(0, 801) == PlateResult::Ok, "case18 first item on plate 0");
    check(combo.itemCount(0) == 1u, "case18 plate 0 holds one item");
    check(combo.tryAddItem(0, FoodTag{}) == PlateResult::NoFoodToPlate,
          "case18 an empty item is refused");
    check(combo.tryAddItem(0, 802) == PlateResult::Ok,
          "case18 second item added to the same plate");
    check(combo.itemCount(0) == 2u, "case18 plate 0 holds two items");
    check(combo.foodTag(0) == 801 && combo.item(0, 1) == 802,
          "case18 items keep the order they were added in");
    check(combo.item(0, 2) == FoodTag{}, "case18 an index beyond the items is empty");
    check(combo.state(0) == PlateState::Loaded, "case18 a two-item plate is still loaded");
    check(combo.tryAddItem(0, 803) == PlateResult::PlateFull,
          "case18 a third item is refused");
    check(combo.itemCount(0) == 2u, "case18 refused third item leaves the plate untouched");
    check(combo.checkInvariants(), "case18 invariants hold with two items");
    check(combo.tryServe(0, &served) == PlateResult::Ok && served == 801,
          "case18 serving returns the first item");
    check(combo.itemCount(0) == 0u, "case18 serving consumes both items");
    check(combo.tryAddItem(0, 804) == PlateResult::PlateNotLoaded,
          "case18 an awaiting plate cannot take an extra item");
    combo.update(combo.returnDelay() + 0.05f, false);
    check(combo.tryBeginWash(0) == PlateResult::Ok, "case18 combo plate into sink");
    combo.update(combo.washDuration() + 0.05f, true);
    check(combo.tryFinishWash(0) == PlateResult::Ok, "case18 combo plate washed");
    check(combo.itemCount(0) == 0u && combo.state(0) == PlateState::Free,
          "case18 washed combo plate is free and empty");
    check(combo.tryAddItem(1, 805) == PlateResult::PlateNotLoaded,
          "case18 a free plate still cannot take an extra item");
    check(combo.tryAddItem(kPlateCount, 806) == PlateResult::InvalidPlateId,
          "case18 an id beyond the last plate is refused");
    checkTotal(combo, "case18 combo");

    // ---- 19. 阶段 2：领盘检查与从盘架发盘（位置由 A 维护，C 只判干净） ----
    PlateSystem rack;
    const PlateId allFour[4] = {0, 1, 2, 3};
    PlateId picked = kInvalidPlateId;
    check(rack.canPickUp(0) == PlateResult::Ok, "case19 a clean plate on the rack can be picked up");
    check(rack.canPickUp(kPlateCount) == PlateResult::InvalidPlateId,
          "case19 an id beyond the last plate cannot be picked up");
    check(rack.tryPlate(0, 901) == PlateResult::Ok, "case19 plate 0 loaded for pickup test");
    check(rack.canPickUp(0) == PlateResult::PlateNotFree,
          "case19 a loaded plate cannot be picked up");
    check(rack.pickFromRack(allFour, 4, &picked) == PlateResult::Ok && picked == 1,
          "case19 pickFromRack skips the loaded plate and returns plate 1");
    check(rack.pickFromRack(allFour, 4, nullptr) == PlateResult::Ok,
          "case19 pickFromRack tolerates a null out pointer");
    const PlateId onlyLoaded[1] = {0};
    check(rack.pickFromRack(onlyLoaded, 1, &picked) == PlateResult::NoFreePlate,
          "case19 no clean plate in the candidate list means NoFreePlate");
    check(rack.pickFromRack(nullptr, 3, &picked) == PlateResult::NoFreePlate &&
              rack.pickFromRack(allFour, 0, &picked) == PlateResult::NoFreePlate,
          "case19 an empty candidate list means NoFreePlate");
    const PlateId withBadId[3] = {99, 0, 2};
    check(rack.pickFromRack(withBadId, 3, &picked) == PlateResult::Ok && picked == 2,
          "case19 pickFromRack skips an out-of-range candidate");
    check(rack.state(2) == PlateState::Free && rack.itemCount(2) == 0u,
          "case19 picking a plate does not change its state or content");
    checkTotal(rack, "case19 rack");

    // A 已经把一只净盘拿在手里时，C 并不知道：Free 不等于“还在盘架”。
    PlateSystem held(2);
    check(held.findFreePlate(&picked) == PlateResult::Ok && picked == 0,
          "case19 findFreePlate still returns a plate that A already took");
    const PlateId rackOnlyOne[1] = {1};
    check(held.pickFromRack(rackOnlyOne, 1, &picked) == PlateResult::Ok && picked == 1,
          "case19 pickFromRack only issues plates still on the rack");
    const PlateId heldList[2] = {0, 1};
    check(held.pickFromRack(heldList, 2, &picked) == PlateResult::Ok && picked == 0,
          "case19 a held plate put back in the candidate list would be issued again");
    checkTotal(held, "case19 held plate");

    // ---- 20. 阶段 4：倒掉盘中菜，Loaded 变 Dirty，清空后可洗回净盘 ----
    PlateSystem discard(2);
    check(discard.tryPlate(0, 901) == PlateResult::Ok,
          "case20 a dish is placed before discarding");
    check(discard.tryDiscardDish(0) == PlateResult::Ok,
          "case20 a loaded plate can be discarded");
    check(discard.state(0) == PlateState::Dirty && discard.itemCount(0) == 0u,
          "case20 discarding clears the dish and makes the plate dirty");
    checkTotal(discard, "case20 discarded plate");

    check(discard.tryDiscardDish(0) == PlateResult::PlateNotLoaded,
          "case20 a dirty plate cannot be discarded again");
    check(discard.tryDiscardDish(1) == PlateResult::PlateNotLoaded,
          "case20 a free plate cannot be discarded");
    check(discard.tryDiscardDish(99) == PlateResult::InvalidPlateId,
          "case20 an invalid plate id is rejected");
    check(discard.tryBeginWash(0) == PlateResult::Ok,
          "case20 a discarded plate can enter the sink");
    discard.update(discard.washDuration() + 0.1f, true);
    check(discard.tryFinishWash(0) == PlateResult::Ok,
          "case20 a discarded plate can be washed and finish");
    check(discard.state(0) == PlateState::Free && discard.itemCount(0) == 0u,
          "case20 the washed plate is free and empty again");
    checkTotal(discard, "case20 washed discard");

    FoodTag servedTag = FoodTag{};
    check(discard.tryPlate(0, 902) == PlateResult::Ok &&
              discard.tryServe(0, &servedTag) == PlateResult::Ok,
          "case20 a plate awaiting return is prepared");
    check(discard.tryDiscardDish(0) == PlateResult::PlateNotLoaded,
          "case20 an awaiting-return plate cannot be discarded");
    discard.update(discard.returnDelay() + 0.1f, false);
    check(discard.state(0) == PlateState::Dirty,
          "case20 the returned plate becomes dirty");
    check(discard.tryDiscardDish(0) == PlateResult::PlateNotLoaded,
          "case20 a returned dirty plate cannot be discarded again");
    checkTotal(discard, "case20 returned plate");

    std::printf("[summary] %d checks, %d failed\n", g_checks, g_failures);
    if (g_failures == 0) {
        std::printf("SELFCHECK PASS\n");
        return true;
    }

    std::printf("SELFCHECK FAIL: %d case(s) failed\n", g_failures);
    return false;
}

}  // namespace nmk
