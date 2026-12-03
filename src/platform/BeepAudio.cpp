#ifdef _WIN32
#include "platform/BeepAudio.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <mmsystem.h>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstring>

#ifdef _MSC_VER
#pragma comment(lib, "winmm.lib")   // PlaySound, waveOut
#endif

namespace {
using Wave = BeepAudio::Wave;
using Note = BeepAudio::Note;

constexpr std::size_t kMaxQueuedNotes = 24;          // 소리가 밀리면 새 소리는 버린다
constexpr std::uint32_t kRate = 22050;               // 8비트 모노
constexpr std::uint32_t kFade = kRate * 3 / 1000;    // 앞뒤 3ms 페이드로 클릭음 방지

std::uint32_t samplesOf(unsigned ms) { return kRate * ms / 1000; }

// 음 하나를 out[at..at+n)에 더한다. 위상을 실수로 계산해야 고음에서 음정이 올라가지 않는다.
// decay > 0이면 실로폰처럼 그 샘플 수에 걸쳐 자연스럽게 줄어들고, 0이면 같은 크기로 유지된다.
void addNote(std::vector<double>& out, std::size_t at, unsigned frequency, std::uint32_t n,
             Wave wave, double amplitude, double decay = 0)
{
    if (frequency == 0) return;   // 쉼표
    constexpr double kTwoPi = 6.283185307179586;
    const std::uint32_t fade = std::min(kFade, n / 2);
    for (std::uint32_t i = 0; i < n; ++i) {
        const double phase = std::fmod(double(i) * frequency / kRate, 1.0);
        double v = 0;
        switch (wave) {
        case Wave::Square:   v = phase < 0.5 ? 1.0 : -1.0; break;
        case Wave::Triangle: v = 4.0 * std::abs(phase - 0.5) - 1.0; break;
        case Wave::Sine:     v = std::sin(kTwoPi * phase); break;
        }
        double env = std::min({ 1.0, double(i) / (fade + 1), double(n - i) / (fade + 1) });
        if (decay > 0) env *= std::exp(-double(i) / decay);
        out[at + i] += v * amplitude * env;
    }
}

std::uint8_t toPcm(double v) { return static_cast<std::uint8_t>(std::clamp(128.0 + v, 0.0, 255.0)); }

// 효과음은 16비트로 만든다. 8비트는 소리가 줄어드는 꼬리에서 지글거리는 잡음이 들린다.
constexpr double kSfxAmplitude = 12000;               // 최대 32767, 음이 겹쳐도 넘치지 않게
constexpr std::uint32_t kRingSamples = kRate * 2 / 5; // 다음 음이 나와도 앞 음이 0.4초 더 울린다

// Beep()은 Windows 10/11의 많은 PC에서 아무 소리도 나지 않는다(비프 드라이버 비활성·PC 스피커 없음).
// 그래서 WAV를 메모리에 만들어 기본 출력 장치로 재생한다. 재생이 끝날 때까지 멈춘다.
// 음마다 PlaySound를 부르면 장치를 여닫느라 음 사이가 끊기므로, 여러 음을 WAV 하나로 이어 붙인다.
void playMelody(const std::deque<Note>& notes)
{
    std::uint32_t samples = kRingSamples;   // 마지막 음의 여운
    for (const Note& note : notes) samples += samplesOf(note.durationMs);
    std::vector<double> mix(samples, 0.0);
    std::size_t at = 0;
    for (const Note& note : notes) {
        const std::uint32_t n = samplesOf(note.durationMs);
        const std::uint32_t ring = std::min<std::uint32_t>(n + kRingSamples, static_cast<std::uint32_t>(samples - at));
        addNote(mix, at, note.frequency, ring, note.wave, kSfxAmplitude, 0.5 * n + kRate / 25.0);
        at += n;
    }

    const std::uint32_t bytes = samples * 2;
    std::vector<std::uint8_t> wav(44 + bytes);
    auto put = [&wav](std::size_t pos, std::uint32_t value, std::size_t bytes) {
        std::memcpy(&wav[pos], &value, bytes);      // WAV는 리틀 엔디언, x86/ARM Windows도 리틀 엔디언
    };
    std::memcpy(&wav[0], "RIFF", 4);  put(4, 36 + bytes, 4);
    std::memcpy(&wav[8], "WAVEfmt ", 8);
    put(16, 16, 4); put(20, 1, 2); put(22, 1, 2);   // PCM, 모노
    put(24, kRate, 4); put(28, kRate * 2, 4);       // 샘플레이트, 초당 바이트
    put(32, 2, 2); put(34, 16, 2);                  // 블록 정렬, 비트 수
    std::memcpy(&wav[36], "data", 4); put(40, bytes, 4);
    for (std::uint32_t i = 0; i < samples; ++i) {
        const auto s = static_cast<std::int16_t>(std::clamp(mix[i], -32767.0, 32767.0));
        std::memcpy(&wav[44 + 2 * i], &s, 2);
    }

    if (PlaySoundA(reinterpret_cast<LPCSTR>(wav.data()), nullptr, SND_MEMORY | SND_SYNC | SND_NODEFAULT)) {
        return;
    }
    for (const Note& note : notes) {                // 출력 장치를 못 쓰면 예전 방식으로
        if (note.frequency == 0) Sleep(note.durationMs);
        else Beep(note.frequency, note.durationMs);
    }
}

// 배경음: 가단조 8마디. {MIDI 음 번호(0=쉼표), 8분음표 개수}
struct Step { int midi; int eighths; };
constexpr unsigned kEighthMs = 200;

const Step kMelody[] = {
    {69,1},{72,1},{76,1},{72,1},{69,1},{72,1},{76,1},{77,1},
    {76,2},{74,1},{72,1},{71,2},{68,2},
    {69,1},{72,1},{76,1},{81,1},{79,1},{77,1},{76,1},{74,1},
    {72,2},{71,2},{69,4},
    {77,1},{76,1},{74,1},{72,1},{74,2},{71,2},
    {76,1},{74,1},{72,1},{71,1},{72,2},{69,2},
    {65,1},{69,1},{72,1},{77,1},{76,1},{72,1},{71,1},{68,1},
    {69,4},{0,2},{64,2},
};
const Step kBass[] = {
    {45,2},{52,2},{45,2},{52,2},
    {40,2},{47,2},{40,2},{44,2},
    {45,2},{52,2},{45,2},{52,2},
    {40,2},{44,2},{45,4},
    {38,2},{45,2},{38,2},{45,2},
    {45,2},{52,2},{45,2},{52,2},
    {41,2},{48,2},{40,2},{44,2},
    {45,4},{40,4},
};

template <std::size_t N>
void addVoice(std::vector<double>& out, const Step (&steps)[N], Wave wave, double amplitude)
{
    std::size_t at = 0;
    for (const Step& s : steps) {
        const std::uint32_t n = samplesOf(kEighthMs * s.eighths);
        const unsigned hz = s.midi == 0 ? 0 : static_cast<unsigned>(440.0 * std::pow(2.0, (s.midi - 69) / 12.0) + 0.5);
        addNote(out, at, hz, n, wave, amplitude);
        at += n;
    }
}

// 효과음이 묻히지 않게 효과음보다 작게 섞는다
std::vector<std::uint8_t> renderMusic()
{
    int eighths = 0;
    for (const Step& s : kMelody) eighths += s.eighths;
    std::vector<double> mix(samplesOf(kEighthMs) * eighths, 0.0);
    addVoice(mix, kMelody, Wave::Square, 12);
    addVoice(mix, kBass, Wave::Triangle, 24);
    std::vector<std::uint8_t> pcm(mix.size());
    std::transform(mix.begin(), mix.end(), pcm.begin(), toPcm);
    return pcm;
}
} // namespace

BeepAudio::BeepAudio()
    : worker_(&BeepAudio::workerLoop, this)
{
    try {
        musicWorker_ = std::thread(&BeepAudio::musicLoop, this);
    } catch (const std::exception&) {
        // 배경음 스레드를 못 만들면 효과음만 낸다
    }
}

BeepAudio::~BeepAudio()
{
    {
        std::lock_guard<std::mutex> lock(mutex_);
        stopping_ = true;
        queue_.clear();
    }
    wake_.notify_all();
    musicWake_.notify_all();
    if (worker_.joinable()) worker_.join();
    if (musicWorker_.joinable()) musicWorker_.join();
}

std::vector<BeepAudio::Note> BeepAudio::melodyOf(Sound sound)
{
    // 거친 사각파 대신 사인파·삼각파를 쓰고, 음마다 실로폰처럼 울리다 사라지게 만든다(playMelody)
    constexpr Wave T = Wave::Triangle, W = Wave::Sine;
    switch (sound) {
    case Sound::Lock:       return { { 330, 40, W } };                                          // 작고 부드러운 "톡"
    case Sound::LineClear:  return { { 1047, 60, W }, { 1319, 60, W }, { 1568, 140, W } };      // 맑게 올라가는 "띠리링"
    case Sound::CurseStart: return { { 466, 140, T }, { 330, 300, T } };                         // 낮게 내려앉는 불길한 음
    case Sound::RoomClear:  return { { 523, 100, W }, { 659, 100, W }, { 784, 100, W }, { 1047, 400, W } };   // 종소리 화음
    case Sound::GameOver:   return { { 392, 220, T }, { 330, 220, T }, { 262, 600, T } };      // 천천히 내려가는 하강
    case Sound::Victory:    return { { 523, 140, W }, { 659, 140, W }, { 784, 140, W }, { 0, 60 },
                                     { 784, 120, W }, { 1047, 600, W } };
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

void BeepAudio::setMusic(bool playing) noexcept
{
    try {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            musicOn_ = playing;
        }
        musicWake_.notify_one();
    } catch (...) {
        // 배경음도 부가 기능
    }
}

void BeepAudio::workerLoop()
{
    while (true) {
        std::deque<Note> notes;
        {
            std::unique_lock<std::mutex> lock(mutex_);
            wake_.wait(lock, [this] { return stopping_ || !queue_.empty(); });
            if (stopping_) return;
            notes.swap(queue_);                     // 쌓인 음을 한 번에 이어서 재생
        }
        playMelody(notes);
    }
}

// 같은 PCM을 가리키는 헤더 두 개를 번갈아 넣어 끊김 없이 반복한다.
void BeepAudio::musicLoop()
{
    std::vector<std::uint8_t> pcm;
    try { pcm = renderMusic(); } catch (...) { return; }

    WAVEFORMATEX format{};
    format.wFormatTag = WAVE_FORMAT_PCM;
    format.nChannels = 1;
    format.nSamplesPerSec = kRate;
    format.nAvgBytesPerSec = kRate;
    format.nBlockAlign = 1;
    format.wBitsPerSample = 8;

    HWAVEOUT out = nullptr;
    WAVEHDR headers[2]{};
    auto close = [&] {
        waveOutReset(out);
        for (WAVEHDR& h : headers) waveOutUnprepareHeader(out, &h, sizeof h);
        waveOutClose(out);
        out = nullptr;
    };

    std::unique_lock<std::mutex> lock(mutex_);
    while (!stopping_) {
        if (musicOn_ && !out) {
            if (waveOutOpen(&out, WAVE_MAPPER, &format, 0, 0, CALLBACK_NULL) != MMSYSERR_NOERROR) {
                out = nullptr;
                musicOn_ = false;                   // 출력 장치가 없으면 배경음 없이 진행
            } else {
                for (WAVEHDR& h : headers) {
                    h = WAVEHDR{};
                    h.lpData = reinterpret_cast<LPSTR>(pcm.data());
                    h.dwBufferLength = static_cast<DWORD>(pcm.size());
                    waveOutPrepareHeader(out, &h, sizeof h);
                    waveOutWrite(out, &h, sizeof h);
                }
            }
        } else if (!musicOn_ && out) {
            close();
        } else if (out) {
            for (WAVEHDR& h : headers) {
                if (h.dwFlags & WHDR_DONE) waveOutWrite(out, &h, sizeof h);
            }
        }
        musicWake_.wait_for(lock, std::chrono::milliseconds(50));
    }
    if (out) close();
}

#endif
