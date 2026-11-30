#pragma once
#include <memory>
#include <optional>
#include <string>
#include "core/Playfield.h"
#include "core/Rules.h"
#include "curse/Curse.h"
#include "platform/Audio.h"
#include "platform/Console.h"
#include "scene/CurseBorder.h"
#include "scene/MagicTimer.h"
#include "scene/PlayView.h"
#include "scene/RoomProgress.h"
#include "story/Castle.h"

// 방 하나를 플레이하는 루프. 원본 main()의 for 루프(키 입력 → 자동 낙하 → Sleep(15))에 해당.
// 판 규칙은 Playfield, 저주는 Curse, 그리기는 PlayView에 맡기고 여기서는 순서만 조율한다.
class RoomPlay {
public:
    enum class Outcome { Cleared, Failed, Quit, Restart };
    using MagicClock = MagicTimer::Clock;

    RoomPlay(Console& console, Audio& audio, const RoomData& room, unsigned seed, int& score,
             MagicClock::time_point (*magicNow)() = &MagicClock::now);

    Outcome run();
    const std::string& failReason() const { return failReason_; }
    bool earnedMagic() const { return earnedMagic_; }

private:
    Console& console_;
    Audio& audio_;
    const RoomData& room_;
    RoomProgress progress_;
    Playfield field_;
    std::unique_ptr<Curse> curse_;
    CurseBorder border_;
    PlayView view_;
    MagicClock::time_point (*magicNow_)();
    MagicTimer magicTimer_;
    bool earnedMagic_ = false;
    double elapsed_ = 0.0;          // 이 방에 들어온 뒤 흐른 시간 (일시정지 제외)
    double fallMs_ = 0.0;           // 자동 낙하 누적 시간
    std::string failReason_;

    Rules currentRules() const;     // 기본 규칙 + 발동 중인 저주 효과
    std::optional<Outcome> handleInput(const Rules& rules, MagicClock::time_point& last);
    void fall(const Rules& rules);
    void hardDrop(const Rules& rules);
    void lockPiece(const Rules& rules);
    std::optional<Outcome> pause();
    bool confirm(const char* message);
    void render(const Rules& rules);
};
