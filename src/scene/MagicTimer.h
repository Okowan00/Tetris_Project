#pragma once
#include <chrono>
#include <optional>

// 방 도전 한 번의 실제 플레이 시간. 시각을 전달받아 대기 없이 검증할 수 있다.
class MagicTimer {
public:
    using Clock = std::chrono::steady_clock;

    void start(Clock::time_point now);
    void pause(Clock::time_point now);
    void resume(Clock::time_point now);

    bool isExpired(Clock::time_point now) const;
    int remainingSeconds(Clock::time_point now) const;

private:
    static constexpr auto kLimit = std::chrono::seconds{180};
    Clock::duration played_{};
    std::optional<Clock::time_point> activeSince_;

    Clock::duration elapsed(Clock::time_point now) const;
};
