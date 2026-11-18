#ifdef _WIN32
#include "platform/BeepAudio.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

namespace {
constexpr std::size_t kMaxQueuedNotes = 24;   // 소리가 밀리면 새 소리는 버린다
}

BeepAudio::BeepAudio()
    : worker_(&BeepAudio::workerLoop, this)
{
}

BeepAudio::~BeepAudio()
{
    {
        std::lock_guard<std::mutex> lock(mutex_);
        stopping_ = true;
        queue_.clear();
    }
    wake_.notify_all();
    if (worker_.joinable()) worker_.join();
}

std::vector<BeepAudio::Note> BeepAudio::melodyOf(Sound sound)
{
    switch (sound) {
    case Sound::Lock:       return { { 180, 25 } };
    case Sound::LineClear:  return { { 660, 60 }, { 880, 90 } };
    case Sound::CurseStart: return { { 220, 90 }, { 185, 140 } };
    case Sound::RoomClear:  return { { 523, 110 }, { 659, 110 }, { 784, 110 }, { 1047, 260 } };
    case Sound::GameOver:   return { { 392, 200 }, { 330, 200 }, { 262, 420 } };
    case Sound::Victory:    return { { 523, 150 }, { 659, 150 }, { 784, 150 }, { 0, 80 },
                                     { 784, 120 }, { 1047, 450 } };
    }
    return {};
}

void BeepAudio::play(Sound sound) noexcept
{
    try {
        std::vector<Note> melody = melodyOf(sound);
        {
            std::lock_guard<std::mutex> lock(mutex_);
            if (stopping_ || queue_.size() + melody.size() > kMaxQueuedNotes) return;
            queue_.insert(queue_.end(), melody.begin(), melody.end());
        }
        wake_.notify_one();
    } catch (...) {
        // 효과음은 부가 기능이라 실패해도 게임을 멈추지 않는다
    }
}

void BeepAudio::workerLoop()
{
    while (true) {
        Note note{};
        {
            std::unique_lock<std::mutex> lock(mutex_);
            wake_.wait(lock, [this] { return stopping_ || !queue_.empty(); });
            if (stopping_) return;
            note = queue_.front();
            queue_.pop_front();
        }
        if (note.frequency == 0) Sleep(note.durationMs);
        else Beep(note.frequency, note.durationMs);
    }
}

#endif
