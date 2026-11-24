#include "scene/RoomPlay.h"
#include <chrono>
#include <cmath>
#include <optional>
#include "curse/CurseBook.h"

namespace {
constexpr int kTickMs = 15;                  // 원본 main 루프의 Sleep(15)
constexpr double kMaxFrameSeconds = 0.25;    // 창 이동 등으로 멈췄다 돌아와도 시간이 튀지 않게
constexpr double kBorderBlinkSeconds = 0.25;
constexpr int kClearPauseMs = 900;
constexpr int kFailPauseMs = 700;
using Clock = std::chrono::steady_clock;
} // namespace

RoomPlay::RoomPlay(Console& console, Audio& audio, const RoomData& room, unsigned seed, int& score)
    : console_(console),
      audio_(audio),
      room_(room),
      score_(score),
      field_(seed, room.stickRate),
      curse_(CurseBook::create(room.number)),
      view_(console)
{
}

Rules RoomPlay::currentRules() const
{
    Rules rules;
    curse_->applyTo(rules);
    return rules;
}

Color RoomPlay::borderColor() const
{
    if (curse_->isAlert()) {
        const bool lit = std::fmod(elapsed_, kBorderBlinkSeconds * 2.0) < kBorderBlinkSeconds;
        return lit ? room_.themeColor : Color::DarkGray;
    }
    return curse_->isActive() ? room_.themeColor : Color::DarkGray;
}

RoomPlay::Outcome RoomPlay::run()
{
    console_.clear();
    view_.invalidate();
    console_.drainKeys();

    auto fail = [this](const std::string& reason) {
        failReason_ = reason;
        audio_.play(Sound::GameOver);
        render(currentRules());
        console_.sleepMs(kFailPauseMs);
        return Outcome::Failed;
    };

    // 일시정지·포기 확인으로 멈춘 시간은 kMaxFrameSeconds까지만 반영된다
    auto last = Clock::now();
    while (true) {
        const auto now = Clock::now();
        double dt = std::chrono::duration<double>(now - last).count();
        last = now;
        if (dt > kMaxFrameSeconds) dt = kMaxFrameSeconds;
        elapsed_ += dt;

        // 1. 키 입력
        if (!handleInput(currentRules())) return Outcome::Quit;
        if (field_.isToppedOut()) return fail("블록이 천장까지 쌓였다.");
        if (lines_ >= room_.targetLines) break;

        // 2. 저주
        if (curse_->update(elapsed_, field_)) audio_.play(Sound::CurseStart);
        if (field_.isToppedOut()) return fail("바닥이 천장까지 솟아올랐다.");
        const Rules rules = currentRules();
        if (rules.timeLimit && elapsed_ >= *rules.timeLimit) {
            return fail("모래시계의 마지막 모래알이 떨어졌다.");
        }

        // 3. 자동 낙하 (원본: i % speed == 0 일 때 한 칸)
        fallMs_ += dt * 1000.0 * rules.gravityScale;
        const double interval = room_.speedTicks * static_cast<double>(kTickMs);
        while (fallMs_ >= interval && !field_.isToppedOut()) {
            fallMs_ -= interval;
            fall(rules);
        }
        if (field_.isToppedOut()) return fail("블록이 천장까지 쌓였다.");
        if (lines_ >= room_.targetLines) break;

        // 4. 그리기
        render(rules);
        console_.sleepMs(kTickMs);
    }

    // 봉인 해제
    render(currentRules());
    audio_.play(Sound::RoomClear);
    view_.drawStatus("봉인문이 열린다!", Color::Yellow);
    console_.sleepMs(kClearPauseMs);
    return Outcome::Cleared;
}

bool RoomPlay::handleInput(const Rules& rules)
{
    while (auto in = console_.pollKey()) {
        switch (in->key) {
        case Key::Left:
        case Key::Right: {
            int dx = (in->key == Key::Left) ? -1 : 1;
            if (rules.invertHorizontal) dx = -dx;
            field_.tryMove(dx);
            break;
        }
        case Key::Up:
            if (rules.canRotate) field_.tryRotate();
            break;
        case Key::Down:
            fall(rules);
            fallMs_ = 0.0;
            break;
        case Key::Space:
            hardDrop(rules);
            fallMs_ = 0.0;
            break;
        case Key::Escape:
            if (confirmQuit()) return false;
            break;
        case Key::Char:
            if (in->ch == 'p' && !pause()) return false;
            break;
        default:
            break;
        }
        if (field_.isToppedOut()) break;
    }
    return true;
}

void RoomPlay::fall(const Rules& rules)
{
    if (!field_.tryFall()) lockPiece(rules);
}

void RoomPlay::hardDrop(const Rules& rules)
{
    while (field_.tryFall()) {}
    lockPiece(rules);
}

void RoomPlay::lockPiece(const Rules& rules)
{
    const LockResult result = field_.lock();
    if (result.toppedOut) return;

    if (result.fullRows.empty()) {
        audio_.play(Sound::Lock);
    } else {
        audio_.play(Sound::LineClear);
        if (rules.showBoard) {   // 암전 중에는 지워지는 줄도 보여 주지 않음
            render(rules);
            view_.animateLineClear(result.fullRows);
        }
        field_.clearRows(result.fullRows);
        // 원본 점수 공식 100 + level * 10 (+ rand() % 10은 뺐다)
        const int cleared = static_cast<int>(result.fullRows.size());
        score_ += cleared * (100 + (room_.number - 1) * 10);
        lines_ += cleared;
    }

    if (curse_->onLock(field_)) audio_.play(Sound::CurseStart);
    field_.spawnNext(rules.giantPieceChance);
}

bool RoomPlay::pause()
{
    view_.drawStatus("일시정지 - 아무 키나 누르면 계속", Color::Yellow);
    const Input in = console_.waitKey();
    view_.invalidate();
    return in.key != Key::Escape || !confirmQuit();
}

bool RoomPlay::confirmQuit()
{
    view_.drawStatus("이 도전을 포기할까요?  Y / N", Color::Yellow);
    while (true) {
        const Input in = console_.waitKey();
        if (in.key == Key::Char && in.ch == 'y') return true;
        if ((in.key == Key::Char && in.ch == 'n') || in.key == Key::Escape) {
            view_.invalidate();
            return false;
        }
    }
}

void RoomPlay::render(const Rules& rules)
{
    const Color border = borderColor();
    view_.drawPlayfield(field_, border, rules.showBoard);

    view_.drawCharacters(elapsed_);

    std::optional<int> next;
    if (rules.showNext) next = field_.nextShape();
    view_.drawNext(next, border);

    HudInfo hud;
    hud.roomNumber = room_.number;
    hud.roomTitle = room_.title;
    hud.curseName = curse_->name();
    hud.curseDescription = curse_->description();
    hud.curseStatus = curse_->status();
    hud.curseActive = curse_->isAlert();
    hud.lines = lines_;
    hud.targetLines = room_.targetLines;
    hud.score = score_;
    if (rules.timeLimit) {
        hud.seconds = *rules.timeLimit - elapsed_;
        hud.countdown = true;
    } else {
        hud.seconds = elapsed_;
    }
    view_.drawHud(hud);
    console_.flush();
}
