#include "scene/RoomPlay.h"
#include <chrono>
#include <optional>
#include "curse/CurseBook.h"

namespace {
constexpr int kTickMs = 15;                  // 원본 main 루프의 Sleep(15)
constexpr double kMaxFrameSeconds = 0.25;    // 창 이동 등으로 멈췄다 돌아와도 시간이 튀지 않게
constexpr int kClearPauseMs = 900;
constexpr int kFailPauseMs = 700;
constexpr const char* kQuitPrompt = "이 도전을 포기할까요?  Y / N";
using Clock = std::chrono::steady_clock;
} // namespace

RoomPlay::RoomPlay(Console& console, Audio& audio, const RoomData& room, unsigned seed, int& score,
                   MagicClock::time_point (*magicNow)())
    : console_(console),
      audio_(audio),
      room_(room),
      progress_(score, room.number, room.targetLines),
      field_(seed, room.stickRate),
      curse_(CurseBook::create(room.number)),
      border_(room.themeColor),
      view_(console),
      magicNow_(magicNow)
{
}

Rules RoomPlay::currentRules() const
{
    Rules rules;
    curse_->applyTo(rules);
    return rules;
}

RoomPlay::Outcome RoomPlay::run()
{
    console_.clear();
    view_.invalidate();
    console_.drainKeys();

    // 방을 플레이하는 동안만 배경음. 포기·예외로 빠져나가도 꺼진다.
    struct MusicGuard {
        Audio& audio;
        ~MusicGuard() { audio.setMusic(false); }
    } music{ audio_ };
    audio_.setMusic(true);

    auto fail = [this](const std::string& reason) {
        failReason_ = reason;
        audio_.setMusic(false);
        audio_.play(Sound::GameOver);
        render(currentRules());
        console_.sleepMs(kFailPauseMs);
        return Outcome::Failed;
    };

    auto last = Clock::now();
    magicTimer_.start(magicNow_());
    while (true) {
        const auto now = Clock::now();
        double dt = std::chrono::duration<double>(now - last).count();
        last = now;
        if (dt > kMaxFrameSeconds) dt = kMaxFrameSeconds;
        elapsed_ += dt;

        // 1. 키 입력
        if (const auto outcome = handleInput(currentRules(), last)) return *outcome;
        if (field_.isToppedOut()) return fail("블록이 천장까지 쌓였다.");
        if (progress_.isCleared()) break;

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
        while (fallMs_ >= interval && !field_.isToppedOut() && !progress_.isCleared()) {
            fallMs_ -= interval;
            fall(rules);
        }
        if (field_.isToppedOut()) return fail("블록이 천장까지 쌓였다.");
        if (progress_.isCleared()) break;

        // 4. 그리기
        render(rules);
        console_.sleepMs(kTickMs);
    }

    // 봉인 해제
    earnedMagic_ = !magicTimer_.isExpired(magicNow_());
    render(currentRules());
    audio_.setMusic(false);
    audio_.play(Sound::RoomClear);
    view_.drawStatus("봉인문이 열린다!", Color::Yellow);
    console_.sleepMs(kClearPauseMs);
    return Outcome::Cleared;
}

std::optional<RoomPlay::Outcome> RoomPlay::handleInput(const Rules& rules, Clock::time_point& last)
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
        case Key::Char: {
            if (in->key == Key::Char && in->ch != 'p') break;
            const auto pausedAt = Clock::now();
            magicTimer_.pause(magicNow_());
            if (in->key == Key::Escape) {
                if (confirm(kQuitPrompt)) return Outcome::Quit;
            } else if (const auto outcome = pause()) {
                return outcome;
            }
            magicTimer_.resume(magicNow_());
            last += Clock::now() - pausedAt;
            break;
        }
        default:
            break;
        }
        if (field_.isToppedOut() || progress_.isCleared()) break;   // 클리어 뒤 남은 키로 다음 블록이 움직이지 않게
    }
    return std::nullopt;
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
        const auto lockedAt = magicNow_();
        audio_.play(Sound::LineClear);
        // 블록이 끝까지 떨어지면서 새로 꽉 찬 줄이 생기면 연쇄로 지운다
        for (auto rows = result.fullRows; !rows.empty(); rows = field_.board().fullLines()) {
            const int clearedLines = static_cast<int>(rows.size());
            // 연쇄로 목표를 채워도 연출이 시작되기 전의 고정 시각을 사용한다.
            if (!progress_.isCleared() && progress_.lines() + clearedLines >= progress_.targetLines()) {
                magicTimer_.pause(lockedAt);
            }
            if (rules.showBoard) {   // 암전 중에는 지워지는 줄도 보여 주지 않음
                render(rules);
                view_.animateLineClear(rows);
            }
            field_.clearRows(rows);
            progress_.recordClearedLines(clearedLines);
        }
    }

    if (progress_.isCleared()) return;
    if (curse_->onLock(field_)) audio_.play(Sound::CurseStart);
    field_.spawnNext(rules.giantPieceChance);
}

std::optional<RoomPlay::Outcome> RoomPlay::pause()
{
    view_.drawStatus("일시정지  R 다시하기  Esc 포기  그 외 계속", Color::Yellow);
    const Input in = console_.waitKey();
    view_.invalidate();
    if (in.key == Key::Char && in.ch == 'r' &&
        confirm("이 스테이지를 다시 시작할까요?  Y / N")) return Outcome::Restart;
    if (in.key == Key::Escape && confirm(kQuitPrompt)) return Outcome::Quit;
    return std::nullopt;
}

bool RoomPlay::confirm(const char* message)
{
    view_.drawStatus(message, Color::Yellow);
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
    const Color border = border_.colorAt(*curse_, elapsed_);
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
    hud.lines = progress_.lines();
    hud.targetLines = progress_.targetLines();
    hud.score = progress_.score();
    if (rules.timeLimit) {
        hud.seconds = *rules.timeLimit - elapsed_;
        hud.countdown = true;
    } else {
        hud.seconds = elapsed_;
    }
    const auto now = magicNow_();
    hud.magicSeconds = magicTimer_.remainingSeconds(now);
    hud.magicExpired = magicTimer_.isExpired(now);
    view_.drawHud(hud);
    console_.flush();
}
