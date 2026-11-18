#pragma once
#ifdef _WIN32
#include <condition_variable>
#include <deque>
#include <mutex>
#include <thread>
#include <vector>
#include "platform/Audio.h"

// Windows API Beep()로 효과음을 낸다.
// Beep()은 소리가 끝날 때까지 멈추기 때문에, 별도 스레드에서 차례로 재생해
// 게임 루프가 멈추지 않게 한다. 스레드는 소멸자에서 정리한다(RAII).
class BeepAudio final : public Audio {
public:
    BeepAudio();
    ~BeepAudio() override;

    BeepAudio(const BeepAudio&) = delete;
    BeepAudio& operator=(const BeepAudio&) = delete;

    void play(Sound sound) noexcept override;

private:
    struct Note {
        unsigned frequency;   // Hz, 0이면 쉼표
        unsigned durationMs;
    };

    static std::vector<Note> melodyOf(Sound sound);
    void workerLoop();

    std::mutex mutex_;
    std::condition_variable wake_;
    std::deque<Note> queue_;
    bool stopping_ = false;
    std::thread worker_;   // 다른 멤버가 준비된 뒤 시작하도록 마지막에 선언
};

#endif
