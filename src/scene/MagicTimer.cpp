#include "scene/MagicTimer.h"

void MagicTimer::start(Clock::time_point now)
{
    played_ = Clock::duration::zero();
    activeSince_ = now;
}

void MagicTimer::pause(Clock::time_point now)
{
    played_ = elapsed(now);
    activeSince_.reset();
}

void MagicTimer::resume(Clock::time_point now)
{
    if (!activeSince_) activeSince_ = now;
}

MagicTimer::Clock::duration MagicTimer::elapsed(Clock::time_point now) const
{
    return activeSince_ ? played_ + (now - *activeSince_) : played_;
}

bool MagicTimer::isExpired(Clock::time_point now) const
{
    return elapsed(now) > kLimit;
}

int MagicTimer::remainingSeconds(Clock::time_point now) const
{
    const auto remaining = kLimit - elapsed(now);
    if (remaining <= Clock::duration::zero()) return 0;
    return static_cast<int>(std::chrono::ceil<std::chrono::seconds>(remaining).count());
}
