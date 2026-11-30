#include "curse/Trigger.h"
#include <cmath>
#include <cstdio>
#include "common/GameError.h"

PeriodicTrigger::PeriodicTrigger(double period, double duration, bool endsOnLock, bool waitAfterEnd)
    : period_(period), duration_(duration), endsOnLock_(endsOnLock), waitAfterEnd_(waitAfterEnd), nextStart_(period)
{
    if (period <= 0.0 || duration < 0.0 || duration > period) {
        throw ConfigError("PeriodicTrigger: 주기는 0보다 크고, 지속 시간은 0 이상 주기 이하여야 합니다.");
    }
}

bool PeriodicTrigger::update(double elapsed)
{
    now_ = elapsed;
    if (active_ && now_ >= activeUntil_) active_ = false;

    if (now_ >= nextStart_) {
        active_ = true;
        activeUntil_ = nextStart_ + duration_;
        nextStart_ = (waitAfterEnd_ ? activeUntil_ : nextStart_) + period_;
        return true;
    }
    return false;
}

bool PeriodicTrigger::notifyLock()
{
    if (endsOnLock_) active_ = false;
    return false;
}

std::string PeriodicTrigger::waitingText() const
{
    int seconds = static_cast<int>(std::ceil(nextStart_ - now_));
    if (seconds < 0) seconds = 0;
    return std::to_string(seconds) + "초";
}

std::string PeriodicTrigger::remainingText() const
{
    if (duration_ <= 0.0) return "";   // 순간 발동형(돌풍, 침식)은 남은 시간이 없다
    double remain = activeUntil_ - now_;
    if (remain < 0.0) remain = 0.0;
    char buf[32];
    std::snprintf(buf, sizeof(buf), " (%.1f초)", remain);
    return buf;
}

LockCountTrigger::LockCountTrigger(int interval)
    : interval_(interval)
{
    if (interval <= 0) throw ConfigError("LockCountTrigger: 간격은 1 이상이어야 합니다.");
}

bool LockCountTrigger::notifyLock()
{
    ++locks_;
    return locks_ % interval_ == 0;
}

std::string LockCountTrigger::waitingText() const
{
    return "블록 " + std::to_string(interval_ - locks_ % interval_) + "개";
}
