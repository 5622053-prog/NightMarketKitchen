// === [本步新增：阶段4一局状态] begin ===
#include "World/RoundState.h"
#include <algorithm>
#include <cmath>

namespace nmk
{
void RoundState::reset()
{
    remaining_ = duration;
    status_ = RoundStatus::Playing;
}

void RoundState::togglePause()
{
    if (!finished()) // 结束后只允许重开
        status_ = playing() ? RoundStatus::Paused : RoundStatus::Playing;
}

float RoundState::advance(float dt)
{
    if (!playing() || !std::isfinite(dt) || dt <= 0.0f)
        return 0.0f;

    // 最后一帧只走到营业结束的时刻，不能把多出来的时间算给锅和订单。
    const double step = std::min(remaining_, static_cast<double>(dt));
    remaining_ -= step;
    if (remaining_ <= 0.00001)
    {
        remaining_ = 0.0;
        status_ = RoundStatus::Finished;
    }
    return static_cast<float>(step);
}

int RoundState::secondsLeft() const
{
    return static_cast<int>(std::ceil(remaining_));
}
}
// === [本步新增：阶段4一局状态] end ===
