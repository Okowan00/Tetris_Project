#pragma once
#include <memory>

// 게임에서 나는 소리 종류
enum class Sound { Lock, LineClear, CurseStart, RoomClear, GameOver, Victory };

// 소리 출력 인터페이스.
// 게임 코드는 '무슨 소리를 낼지'만 정하고, '어떻게 낼지'는 구현 클래스가 정한다.
// 소리가 안 나도 게임은 계속되어야 하므로 play는 예외를 던지지 않는다(noexcept).
class Audio {
public:
    Audio() = default;
    Audio(const Audio&) = delete;                  // 다형성 부모: 값 복사·대입으로 인한 슬라이싱 방지
    Audio& operator=(const Audio&) = delete;
    virtual ~Audio() = default;
    virtual void play(Sound sound) noexcept = 0;
    virtual void setMusic(bool playing) noexcept = 0;   // 배경음 켜기/끄기 (반복 재생)
};

// 아무 소리도 내지 않는 구현 (Mac·Linux, 또는 소리 장치를 쓸 수 없을 때)
class SilentAudio final : public Audio {
public:
    void play(Sound) noexcept override {}
    void setMusic(bool) noexcept override {}
};

// 현재 플랫폼에 맞는 Audio 생성. 실패하면 SilentAudio로 대신한다.
std::unique_ptr<Audio> createAudio();
