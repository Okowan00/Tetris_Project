#include "platform/Audio.h"

#ifdef _WIN32
#include "platform/BeepAudio.h"
#endif

std::unique_ptr<Audio> createAudio()
{
#ifdef _WIN32
    try {
        return std::make_unique<BeepAudio>();
    } catch (const std::exception&) {
        // 스레드를 만들 수 없는 등 소리 준비에 실패하면 무음으로 진행
    }
#endif
    return std::make_unique<SilentAudio>();
}
