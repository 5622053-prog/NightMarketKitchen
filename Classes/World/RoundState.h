#pragma once

// === [本步新增：阶段4一局状态] begin ===
namespace nmk
{
// 一局的总时间由这里管理。每一张订单的寿命仍由 OrderBook 管理。
enum class RoundStatus { Playing, Paused, Finished };

class RoundState
{
public:
    static constexpr int targetScore = 8;
    void reset();
    void togglePause();
    float advance(float dt);  // 返回本帧允许各模块使用的秒数
    bool playing() const { return status_ == RoundStatus::Playing; }
    bool finished() const { return status_ == RoundStatus::Finished; }
    int secondsLeft() const;

private:
    static constexpr double duration = 180.0;
    double remaining_ = duration;
    RoundStatus status_ = RoundStatus::Playing;
};
}
// === [本步新增：阶段4一局状态] end ===
