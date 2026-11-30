#pragma once
#ifdef _WIN32
#include <condition_variable>
#include <deque>
#include <mutex>
#include <thread>
#include <vector>
#include "platform/Audio.h"

// 효과음과 배경음을 낸다. Beep()은 최신 Windows에서 소리가 안 나는 경우가 많아 직접 만든 음을 재생한다.
// 효과음은 PlaySound(끝날 때까지 멈춤), 배경음은 별도 waveOut 장치로 반복 재생하며 Windows가 둘을 섞는다.
// 둘 다 별도 스레드에서 돌려 게임 루프가 멈추지 않게 한다. 스레드는 소멸자에서 정리한다(RAII).
class BeepAudio final : public Audio {
public:
    BeepAudio();
    ~BeepAudio() override;

    BeepAudio(const BeepAudio&) = delete;
    BeepAudio& operator=(const BeepAudio&) = delete;

    void play(Sound sound) noexcept override;
    void setMusic(bool playing) noexcept override;

    enum class Wave { Square, Triangle, Sine };   // 음색: 사각파(또렷함), 삼각파(부드러움), 사인파(맑은 종소리)
    struct Note {
        unsigned frequency;   // Hz, 0이면 쉼표
        unsigned durationMs;
        Wave wave = Wave::Square;
    };

private:
    static std::vector<Note> melodyOf(Sound sound);
    void workerLoop();
    void musicLoop();

    std::mutex mutex_;
    std::condition_variable wake_;
    std::condition_variable musicWake_;
    std::deque<Note> queue_;
    bool musicOn_ = false;
    bool stopping_ = false;
    std::thread worker_;        // 다른 멤버가 준비된 뒤 시작하도록 마지막에 선언
    std::thread musicWorker_;
};

#endif
