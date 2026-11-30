#include <iostream>
#include <chrono>
#include <cstddef>
#include <optional>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>
#include "core/Playfield.h"
#include "platform/Input.h"
#include "core/Rules.h"
#include "common/GameError.h"
#include "curse/CurseBook.h"
#include "scene/Animation.h"
#include "scene/CurseBorder.h"
#include "scene/FinalAttackScene.h"
#include "scene/RoomPlay.h"
#include "scene/RoomProgress.h"
#include "scene/PlayScene.h"
#include "scene/RoomEntryScene.h"
#include "scene/StoryScenes.h"
#include "scene/StoryView.h"

namespace {

void check(bool condition, const char* message)
{
    if (!condition) throw std::runtime_error(message);
}

void expectPose(const Playfield& field, int x, int y, int angle)
{
    const auto& piece = field.piece();
    check(piece.x() == x && piece.y() == y && piece.angle() == angle,
          "Unexpected active piece position or rotation");
}

void drop(Playfield& field)
{
    while (field.tryFall()) {}
}

void testProgress()
{
    for (int room = 1; room <= 10; ++room) {
        int score = 250;
        RoomProgress progress(score, room, 3);
        const int points = 100 + (room - 1) * 10;
        check(progress.lines() == 0 && progress.targetLines() == 3 &&
                  progress.score() == 250 && !progress.isCleared(), "Initial room progress");
        progress.recordClearedLines(2);
        check(progress.lines() == 2 && score == 250 + 2 * points &&
                  progress.score() == score && !progress.isCleared(), "Two-line score");
        progress.recordClearedLines(1);
        check(progress.lines() == 3 && score == 250 + 3 * points &&
                  progress.isCleared(), "Clear at target");
        progress.recordClearedLines(1);
        check(progress.lines() == 4 && score == 250 + 4 * points &&
                  progress.isCleared(), "Clear above target");
    }
}

void testMovement()
{
    // A 99 stick rate forces I pieces for every seed.
    Playfield field(42, 99);
    check(field.tryMove(-4), "Move left");
    expectPose(field, 1, -3, 0);
    check(!field.tryMove(-1), "Left wall blocks movement");
    expectPose(field, 1, -3, 0);
    check(field.tryFall(), "Fall by one row");
    expectPose(field, 1, -2, 0);
    check(field.tryRotate(), "Rotate with no kick");
    expectPose(field, 1, -2, 1);
    check(field.tryMove(11), "Move vertical I to right wall");
    check(!field.tryRotate(), "Every right-wall kick is blocked");
    expectPose(field, 12, -2, 1);
    check(field.tryMove(-1) && field.tryRotate(), "Two-column wall kick");
    expectPose(field, 9, -2, 2);
    drop(field);
    check(!field.tryFall(), "Floor blocks movement");
    expectPose(field, 9, Board::kPlayRows - 1, 2);

    Playfield obstacle(42, 99);
    check(obstacle.tryRotate(), "Prepare vertical obstacle");
    drop(obstacle);
    check(!obstacle.lock().toppedOut, "Lock vertical I");
    obstacle.spawnNext(0);
    drop(obstacle);
    expectPose(obstacle, 5, Board::kPlayRows - 5, 0);
    const auto rotated = obstacle.piece().rotated();
    check(obstacle.board().collides(rotated) &&
              !obstacle.board().collides(rotated.moved(-1, 0)) &&
              !obstacle.board().collides(rotated.moved(1, 0)), "Both one-column kicks fit");
    check(obstacle.tryRotate(), "Kick around a stack");
    expectPose(obstacle, 4, Board::kPlayRows - 5, 1);
}

void testLineClear()
{
    Playfield field(42, 99);
    // Stack two horizontal layers while leaving the middle open until last.
    for (const int x : {1, 9}) {
        for (int layer = 0; layer < 2; ++layer) {
            check(field.tryMove(x - field.piece().x()), "Place side I");
            drop(field);
            const auto result = field.lock();
            check(!result.toppedOut && result.fullRows.empty(), "Incomplete side row");
            field.spawnNext(0);
        }
    }
    check(field.tryRotate(), "Prepare vertical I");
    check(field.tryMove(1 - field.piece().x()), "Place I above side stack");
    drop(field);
    check(field.lock().fullRows.empty(), "Lock marker above full rows");
    field.spawnNext(0);

    // Delay clearing the first full row to exercise Playfield's multi-row clear.
    drop(field);
    check(field.lock().fullRows == std::vector<int>{Board::kPlayRows - 1}, "Detect bottom row");
    field.spawnNext(0);
    drop(field);
    const auto result = field.lock();
    check(!result.toppedOut &&
              result.fullRows == std::vector<int>{Board::kPlayRows - 2, Board::kPlayRows - 1},
          "Detect two rows in top-to-bottom order");
    field.clearRows(result.fullRows);
    check(field.board().fullLines().empty(), "Both rows removed");
    for (int row = 0; row < Board::kPlayRows; ++row) {
        for (int col = Board::kFirstCol; col <= Board::kLastCol; ++col) {
            const bool marker = col == 1 && row >= Board::kPlayRows - 4;
            check(field.board().at(row, col) == (marker ? CellType::Block : CellType::Empty),
                  "Rows above clear descend and other cells become empty");
        }
    }

    // A floating horizontal I above a cleared row moves down by exactly one row, not to the floor.
    Board board;
    Tetromino floating(0);
    check(board.merge(floating.moved(1 - floating.x(), 5 - floating.y())), "Place floating I");
    board.removeLine(Board::kPlayRows - 1);
    for (int col = 1; col <= 4; ++col) {
        check(board.at(5, col) == CellType::Empty && board.at(6, col) == CellType::Block &&
                  board.at(Board::kPlayRows - 1, col) == CellType::Empty, "Floating cells drop one row only");
    }
}

Rules rulesFor(const Curse& curse)
{
    Rules rules;
    curse.applyTo(rules);
    return rules;
}

template <typename T>
void testTimedRule(int room, double period, double duration, T Rules::*member, T activeValue,
                   bool endsOnLock = false, bool waitAfterEnd = false)
{
    const double second = waitAfterEnd ? 2 * period + duration : 2 * period;   // 두 번째 발동 시각
    auto curse = CurseBook::create(room);
    Playfield field(42, 99);
    const T defaultValue = Rules{}.*member;
    check(!curse->update(period - 0.01, field) && rulesFor(*curse).*member == defaultValue,
          "Timed rule inactive before trigger");
    check(curse->update(period, field) && curse->isAlert() &&
              rulesFor(*curse).*member == activeValue, "Timed rule activates on schedule");
    check(!curse->update(period + duration - 0.01, field) &&
              rulesFor(*curse).*member == activeValue, "Timed rule remains active until expiry");
    check(!curse->onLock(field) &&
              rulesFor(*curse).*member == (endsOnLock ? defaultValue : activeValue),
          "Expected rule state after lock");
    check(!curse->update(period + duration, field) && !curse->isAlert() &&
              rulesFor(*curse).*member == defaultValue, "Timed rule expires");
    check(!curse->update(second - 0.01, field), "Timed rule waits a full period");
    check(curse->update(second, field) && rulesFor(*curse).*member == activeValue,
          "Timed rule reactivates");
    check(!curse->update(second + duration, field) &&
              rulesFor(*curse).*member == defaultValue, "Timed rule expires without a lock");
}

int countCells(const Playfield& field, CellType type, int row)
{
    int count = 0;
    for (int col = Board::kFirstCol; col <= Board::kLastCol; ++col) {
        if (field.board().at(row, col) == type) ++count;
    }
    return count;
}

void testCurses()
{
    testTimedRule(1, 12.0, 4.0, &Rules::canRotate, false, true);
    testTimedRule(2, 10.0, 4.0, &Rules::gravityScale, 2.0);
    testTimedRule(4, 12.0, 5.0, &Rules::showNext, false);
    testTimedRule(5, 12.0, 4.0, &Rules::invertHorizontal, true);
    testTimedRule(10, 12.0, 4.0, &Rules::showBoard, false, false, true);

    Playfield shoveField(42, 99);
    auto shove = CurseBook::create(3);
    check(!shove->update(7.99, shoveField), "Shove waits eight seconds");
    expectPose(shoveField, 5, -3, 0);
    check(shove->update(8.0, shoveField), "Shove fires");
    expectPose(shoveField, 6, -3, 0);
    check(!shove->update(8.5, shoveField) && shove->isAlert(), "Shove alert persists");
    expectPose(shoveField, 6, -3, 0);
    const auto movedStatus = shove->status();
    check(!shove->update(9.2, shoveField) && !shove->isAlert(), "Shove alert expires");
    check(shoveField.tryMove(3), "Move I against wall");
    check(shove->update(16.0, shoveField) && shove->status() != movedStatus, "Blocked shove status");
    expectPose(shoveField, 9, -3, 0);

    Playfield poisonField(42, 99);
    auto poison = CurseBook::create(6);
    check(!poison->update(100.0, poisonField), "Poison does not use elapsed time");
    for (int lock = 1; lock <= 8; ++lock) {
        drop(poisonField);
        check(!poisonField.lock().toppedOut, "Lock a block before poison notification");
        check(poison->onLock(poisonField) == (lock % 4 == 0), "Poison triggers every fourth lock");
        int poisonCells = 0;
        for (int row = 0; row < Board::kPlayRows; ++row) {
            poisonCells += countCells(poisonField, CellType::Poison, row);
        }
        check(poisonCells == lock / 4, "One poison cell placed per trigger");
        poisonField.spawnNext(0);
    }

    auto giant = CurseBook::create(7);
    auto timer = CurseBook::create(8);
    check(giant->isActive() && !giant->isAlert() &&
              rulesFor(*giant).giantPieceChance == 25, "Passive giant chance");
    check(timer->isActive() && !timer->isAlert() &&
              rulesFor(*timer).timeLimit == 120.0, "Passive time limit");
    check(!giant->update(121.0, shoveField) && !timer->update(121.0, shoveField) &&
              rulesFor(*giant).giantPieceChance == 25 &&
              rulesFor(*timer).timeLimit == 120.0, "Passive effects persist without firing");

    Playfield garbageField(42, 99);
    auto garbage = CurseBook::create(9);
    const int bottom = Board::kPlayRows - 1;
    check(!garbage->update(19.99, garbageField) &&
              countCells(garbageField, CellType::Empty, bottom) == 12, "Garbage waits 20 seconds");
    check(garbage->update(20.0, garbageField) &&
              countCells(garbageField, CellType::Garbage, bottom) == 11 &&
              countCells(garbageField, CellType::Empty, bottom) == 1, "Garbage row with one hole");
    check(!garbage->update(21.3, garbageField) && !garbage->isAlert() &&
              countCells(garbageField, CellType::Empty, bottom - 1) == 12, "Garbage fires once");
    check(garbage->update(40.0, garbageField) &&
              countCells(garbageField, CellType::Garbage, bottom - 1) == 11, "Garbage raises old row");
}

void testPieceGeneration()
{
    constexpr unsigned seed = 42;
    constexpr int stickRate = 30;
    std::mt19937 rng(seed);
    std::mt19937 expectedRng(seed);
    PieceGenerator generator(rng, stickRate);
    for (const int giantChance : {0, 25, 100}) {
        for (int i = 0; i < 200; ++i) {
            int expected;
            if (giantChance > 0 && static_cast<int>(expectedRng() % 100) < giantChance) {
                expected = Tetromino::kGiantT;
            } else if (static_cast<int>(expectedRng() % 100) <= stickRate) {
                expected = 0;
            } else {
                expected = static_cast<int>(expectedRng() % 6) + 1;
            }
            check(generator.next(giantChance) == expected, "Piece roll or RNG sequence changed");
        }
    }
}

void testCurseBorder()
{
    const CurseBorder border(Color::SkyBlue);
    Playfield field(42, 99);

    const auto timed = CurseBook::create(1);
    check(border.colorAt(*timed, 0.0) == Color::DarkGray, "Border is gray before the curse");
    double now = 0.0;
    while (!timed->isAlert() && now < 120.0) timed->update(now += 1.0, field);
    check(timed->isAlert(), "Timed curse starts");
    check(border.colorAt(*timed, 10.0) == Color::SkyBlue &&
              border.colorAt(*timed, 10.2) == Color::SkyBlue, "Border is lit first");
    check(border.colorAt(*timed, 10.25) == Color::DarkGray &&
              border.colorAt(*timed, 10.4) == Color::DarkGray, "Border blinks off");
    check(border.colorAt(*timed, 10.5) == Color::SkyBlue, "Border blink repeats");
    while (timed->isAlert() && now < 240.0) timed->update(now += 1.0, field);
    check(!timed->isAlert() && border.colorAt(*timed, 10.0) == Color::DarkGray,
          "Border is gray after the curse");

    const auto passive = CurseBook::create(7);
    check(passive->isActive() && !passive->isAlert(), "Giant curse is passive");
    check(border.colorAt(*passive, 10.0) == Color::SkyBlue &&
              border.colorAt(*passive, 10.25) == Color::SkyBlue, "Passive border does not blink");
}

template <typename Action>
void expectConfigError(Action action, const char* message)
{
    try {
        action();
    } catch (const ConfigError&) {
        return;
    }
    throw std::runtime_error(message);
}

void testAnimation()
{
    const std::vector<Animation::Frame> frames{ { "a", Sprite({ "0." }) }, { "b", Sprite({ ".f" }) } };
    const Animation animation(frames, { 0, 1, 1 }, 0.5);
    const Sprite* a = &animation.frame("a");
    const Sprite* b = &animation.frame("b");
    check(a != b && a->isOpaque(0, 0) && !a->isOpaque(1, 0), "Sprite transparency");
    check(&animation.frameAt(-1.0) == a && &animation.frameAt(0.0) == a &&
              &animation.frameAt(0.49) == a, "First frame");
    check(&animation.frameAt(0.5) == b && &animation.frameAt(1.0) == b, "Frame order");
    check(&animation.frameAt(1.5) == a, "Animation repeats");

    expectConfigError([&] { animation.frame("missing"); }, "Unknown frame name");
    expectConfigError([] { Animation({}, {}, 0.5); }, "Empty animation");
    expectConfigError([&] { Animation(frames, { 2 }, 0.5); }, "Invalid frame order");
    expectConfigError([&] { Animation(frames, { 0 }, 0.0); }, "Invalid frame interval");
    expectConfigError([] {
        Animation({ { "a", Sprite({ "0" }) }, { "b", Sprite({ "00" }) } }, { 0 }, 0.5);
    }, "Mismatched frame sizes");
}

using namespace std::chrono_literals;

void testMagicTimer()
{
    const MagicTimer::Clock::time_point start{};
    MagicTimer timer;
    timer.start(start);
    check(timer.remainingSeconds(start) == 180, "Magic countdown starts at 03:00");
    check(!timer.isExpired(start + 179s) && timer.remainingSeconds(start + 179s) == 1,
          "179 seconds stays eligible");
    check(!timer.isExpired(start + 180s) && timer.remainingSeconds(start + 180s) == 0,
          "Exactly 180 seconds stays eligible");
    check(timer.isExpired(start + 180s + MagicTimer::Clock::duration{1}),
          "Any time over 180 seconds expires");
    timer.pause(start + 100s);
    check(timer.remainingSeconds(start + 500s) == 80, "Paused time is excluded");
    timer.resume(start + 500s);
    check(!timer.isExpired(start + 580s) && timer.isExpired(start + 581s),
          "Resumed timer keeps the time played");
    timer.start(start + 600s);
    check(timer.remainingSeconds(start + 600s) == 180, "New attempt resets countdown");
}

void testPrinceMagic()
{
    PrinceMagic magic;
    check(magic.count() == 0 && magic.acquiredStages().empty(), "Empty collection");
    for (const int stage : {5, 2, 1, 2, 0, 11}) magic.acquire(stage);
    check(magic.has(5) && !magic.has(3) && magic.count() == 3 &&
              magic.acquiredStages() == std::vector<int>{1, 2, 5}, "Unique sorted stage IDs");
    for (int stage = 10; stage >= 1; --stage) magic.acquire(stage);
    check(magic.count() == 10 &&
              magic.acquiredStages() == std::vector<int>{1, 2, 3, 4, 5, 6, 7, 8, 9, 10},
          "All ten stages can be recorded");
    magic.reset();
    check(magic.count() == 0 && !magic.has(5) && magic.acquiredStages().empty(), "Reset magic");
}

class ScriptedConsole final : public Console {
public:
    struct Event {
        std::optional<Input> input;
        std::chrono::seconds advance{};
    };

    std::vector<Event> events;
    inline static MagicTimer::Clock::time_point now{};
    static MagicTimer::Clock::time_point readClock() { return now; }

    void moveTo(int x, int y) override
    {
        x_ = x;
        y_ = y;
    }
    void setColor(Color, Color) override {}
    void clear() override {}
    void write(const std::string& text) override
    {
        if (y_ == 15 && x_ == StoryView::centerX(text)) clearResult = text;
        if (x_ != PlayView::kPanelX) return;
        if (y_ == 13) lineHud = text;
        if (y_ == 14) scoreHud = text;
        if (y_ == 16) magicHud.push_back(text);
    }

    std::optional<Input> pollKey() override
    {
        if (next_ == events.size()) throw std::runtime_error("Unexpected input poll");
        const auto& event = events[next_++];
        now += event.advance;
        return event.input;
    }

    std::string lineHud;
    std::string scoreHud;
    std::string clearResult;
    std::vector<std::string> magicHud;

private:
    int x_ = 0;
    int y_ = 0;
    std::size_t next_ = 0;
};

void testSpriteEffects()
{
    // 2x3 그림: 위에서부터 "c.", "e9", "4f"
    const Sprite sprite({ "c.", "e9", "4f" });

    const Sprite rotated = sprite.rotatedCounterClockwise();
    check(rotated.width() == 3 && rotated.height() == 2, "Rotation swaps width and height");
    check(!rotated.isOpaque(0, 0) && rotated.colorAt(1, 0) == Color::Blue &&
              rotated.colorAt(2, 0) == Color::White, "Rotated top row is the old right column");
    check(rotated.colorAt(0, 1) == Color::Red && rotated.colorAt(1, 1) == Color::Yellow &&
              rotated.colorAt(2, 1) == Color::DarkRed, "Rotated bottom row is the old left column");

    const Sprite gray = sprite.grayscale();
    check(gray.width() == 2 && gray.height() == 3 && !gray.isOpaque(1, 0), "Grayscale keeps size and transparency");
    for (int y = 0; y < gray.height(); ++y) {
        for (int x = 0; x < gray.width(); ++x) {
            if (!gray.isOpaque(x, y)) continue;
            const Color c = gray.colorAt(x, y);
            check(c == Color::Black || c == Color::DarkGray || c == Color::Gray || c == Color::White,
                  "Grayscale uses only gray colors");
        }
    }
    check(gray.colorAt(0, 2) == Color::DarkGray && gray.colorAt(0, 0) == Color::Gray &&
              gray.colorAt(1, 2) == Color::White, "Dark colors stay darker than bright colors");
}

void appendClearInputs(ScriptedConsole& console)
{
    for (const auto key : {Key::Left, Key::Left, Key::Left, Key::Left, Key::Space, Key::Space,
                           Key::Right, Key::Right, Key::Right, Key::Right, Key::Space}) {
        console.events.push_back({Input{key}});
    }
    console.events.push_back({std::nullopt});
}

void testRoomPlay(std::chrono::seconds playTime, bool paused, int stageNumber)
{
    RoomData room;
    room.number = stageNumber;
    room.targetLines = 1;
    room.speedTicks = 10;
    room.stickRate = 99;
    ScriptedConsole console;
    // Setup delay is consumed by drainKeys. The next poll yields a live frame.
    console.events = {{std::nullopt, 300s}, {std::nullopt}};
    if (paused) {
        console.events.push_back({Input{Key::Char, 'p'}, 60s});
        console.events.push_back({Input{Key::Escape}, 500s});
        console.events.push_back({Input{Key::Char, 'n'}, 500s});
        playTime -= 60s;
    }
    console.events.push_back({std::nullopt, playTime});
    appendClearInputs(console);
    SilentAudio audio;
    int score = 250;
    RoomPlay play(console, audio, room, 42, score, &ScriptedConsole::readClock);
    const int expectedScore = 350 + (stageNumber - 1) * 10;
    check(play.run() == RoomPlay::Outcome::Cleared && score == expectedScore,
          "Room still clears and adds score after the magic countdown");
    const bool eligible = playTime + (paused ? 60s : 0s) <= 180s;
    check(play.earnedMagic() == eligible, "Room awards magic at the inclusive deadline");
    check(console.lineHud.find("1 / 1") != std::string::npos &&
              console.scoreHud.find(std::to_string(expectedScore)) != std::string::npos,
          "Final HUD shows progress");
    check(console.magicHud.front().find("03:00") != std::string::npos, "Fresh attempt HUD");
    check((console.magicHud.back().find("마법 획득 불가") == std::string::npos) == eligible,
          "HUD shows when magic has expired");
}

void testLockMagicDeadline()
{
    class DelayedClearAudio final : public Audio {
        void play(Sound sound) noexcept override
        {
            if (sound == Sound::LineClear) ScriptedConsole::now += 1s;
        }
        void setMusic(bool) noexcept override {}
    } audio;

    RoomData room{1, "", Chapter::Rising, 1, 10, 99, Color::Gray, ""};
    ScriptedConsole console;
    console.events = {{std::nullopt}};
    // The last I fills one row at the deadline; the clear animation then pushes the clock past it.
    const std::vector<int> columns{2, 9, 8, 1, 5, 5, 9, 1};
    for (std::size_t i = 0; i < columns.size(); ++i) {
        const int column = columns[i];
        for (int x = 5; x != column; x += column < 5 ? -1 : 1) {
            console.events.push_back({Input{column < 5 ? Key::Left : Key::Right}});
        }
        console.events.push_back({Input{Key::Space}, i + 1 == columns.size() ? 180s : 0s});
    }
    int score = 0;
    RoomPlay play(console, audio, room, 42, score, &ScriptedConsole::readClock);
    check(play.run() == RoomPlay::Outcome::Cleared && score == 100 && play.earnedMagic(),
          "Magic deadline uses the lock time, not the end of the clear animation");
}

void testRetryAndNewGame()
{
    ScriptedConsole failed;
    failed.events = {{std::nullopt}, {std::nullopt, 181s}};
    for (int i = 0; i < 24; ++i) failed.events.push_back({Input{Key::Space}});
    SilentAudio audio;
    RoomData room{1, "", Chapter::Rising, 1, 10, 99, Color::Gray, ""};
    int score = 0;
    RoomPlay attempt(failed, audio, room, 42, score, &ScriptedConsole::readClock);
    check(attempt.run() == RoomPlay::Outcome::Failed && !attempt.earnedMagic(),
          "An expired attempt can still top out");

    const Castle castle;
    const StoryScript script;
    ScriptedConsole retryScreen;
    retryScreen.events = {{std::nullopt}, {Input{Key::Other}}, {std::nullopt},
                          {Input{Key::Char, 'r'}}};
    GameContext context{retryScreen, audio, castle, script, std::mt19937{42}};
    context.magic.acquire(2);
    GameOverScene gameOver(1, attempt.failReason());
    const auto retry = gameOver.run(context);
    check(dynamic_cast<PlayScene*>(retry.get()) && context.magic.has(2),
          "Retry returns to play and retains previous magic");
    testRoomPlay(179s, false, 1);

    ScriptedConsole newGame;
    newGame.events = {{std::nullopt}, {Input{Key::Enter}}};
    GameContext newGameContext{newGame, audio, castle, script, std::mt19937{42}};
    newGameContext.magic = context.magic;
    TitleScene title;
    const auto prologue = title.run(newGameContext);
    check(dynamic_cast<PrologueScene*>(prologue.get()) && newGameContext.magic.acquiredStages().empty(),
          "Starting the story wipes previously acquired magic");
}

void testStageRestart()
{
    const Castle castle;
    const StoryScript script;
    SilentAudio audio;
    ScriptedConsole console;
    console.events = {{std::nullopt}, {Input{Key::Space}}, {Input{Key::Char, 'p'}},
                      {Input{Key::Char, 'r'}}, {Input{Key::Char, 'y'}},
                      {std::nullopt}, {std::nullopt},
                      {Input{Key::Escape}}, {Input{Key::Char, 'y'}}};
    GameContext context{console, audio, castle, script, std::mt19937{42}};
    context.score = 250;
    context.magic.acquire(1);
    PlayScene stage(2);
    const auto restart = stage.run(context);
    check(dynamic_cast<PlayScene*>(restart.get()), "Confirmed restart goes straight to play");
    const auto quit = restart->run(context);
    check(dynamic_cast<TitleScene*>(quit.get()) && context.score == 250 && context.magic.has(1),
          "Restart preserves score and magic from previous rooms");
    check(console.magicHud.back().find("03:00") != std::string::npos &&
              console.lineHud.find("0 / 6") != std::string::npos,
          "Restart starts the same room with fresh progress and magic time");
}

void testRestartCancellation()
{
    RoomData room{1, "", Chapter::Rising, 1, 10, 99, Color::Gray, ""};
    ScriptedConsole console;
    console.events = {{std::nullopt}};
    appendClearInputs(console);
    // Leave the final block in play so these inputs must finish the original board.
    console.events.pop_back();
    console.events.pop_back();
    console.events.push_back({Input{Key::Char, 'p'}, 179s});
    console.events.push_back({Input{Key::Char, 'r'}, 500s});
    console.events.push_back({Input{Key::Char, 'n'}, 500s});
    console.events.push_back({Input{Key::Space}, 1s});

    SilentAudio audio;
    int score = 250;
    RoomPlay play(console, audio, room, 42, score, &ScriptedConsole::readClock);
    check(play.run() == RoomPlay::Outcome::Cleared && play.earnedMagic() && score == 350,
          "Canceling restart preserves the board and excludes confirmation time");
}

void testRoomClearScene(int roomNumber, bool earnedMagic, const std::string& expectedMessage)
{
    const Castle castle;
    const StoryScript script;
    SilentAudio audio;
    ScriptedConsole console;
    console.events = {{std::nullopt}, {Input{Key::Other}}, {std::nullopt}, {Input{Key::Enter}}};
    GameContext context{console, audio, castle, script, std::mt19937{42}};
    context.magic.acquire(1);
    RoomClearScene cleared(roomNumber, earnedMagic);
    const auto next = cleared.run(context);
    if (castle.isLastRoom(roomNumber)) {
        check(dynamic_cast<FinalAttackScene*>(next.get()) != nullptr, "Last clear leads to final attack");
        for (const auto& events : {std::vector<ScriptedConsole::Event>{},
                                   std::vector<ScriptedConsole::Event>{
                                       {std::nullopt}, {Input{Key::Enter}}, {std::nullopt}}}) {
            ScriptedConsole attackConsole;
            attackConsole.events = events;
            GameContext attackContext{attackConsole, audio, castle, script, std::mt19937{42}};
            attackContext.magic.acquire(10);
            if (!events.empty()) attackContext.magic.acquire(1);
            const auto ending = next->run(attackContext);
            check(dynamic_cast<EndingScene*>(ending.get()) != nullptr,
                  "Final attack leads to the ending with or without attack sprites to play");
        }
    } else {
        check(dynamic_cast<RoomEntryScene*>(next.get()) != nullptr, "Clear leads to next room");
    }
    check(context.magic.has(1), "Clear screen retains previous magic");
    check(console.clearResult == expectedMessage, "Clear screen displays this attempt's magic result");
}

} // namespace

void testHangulKeys()
{
    check(keysFromHangul(U'\u314E') == "g", "Hangul jamo maps to same-position key");   // ㅎ
    check(keysFromHangul(U'\u3154') == "p", "Hangul vowel maps to pause key");          // ㅔ
    check(keysFromHangul(U'\u315B') == "y" && keysFromHangul(U'\u315C') == "n",
          "Hangul vowels map to y/n keys");                                              // ㅛ ㅜ
    check(keysFromHangul(U'\uD558') == "gk", "Hangul syllable decomposes into keys");    // 하
    check(keysFromHangul(U'\uB2ED') == "ekfr", "Hangul syllable with double final");     // 닭
    check(keysFromHangul(U'A').empty(), "Non-Hangul yields no keys");
}

int main()
{
    try {
        testProgress();
        testMovement();
        testLineClear();
        testCurses();
        testPieceGeneration();
        testCurseBorder();
        testAnimation();
        testSpriteEffects();
        testMagicTimer();
        testPrinceMagic();
        testRoomPlay(179s, false, 1);
        testRoomPlay(180s, true, 1);
        testRoomPlay(181s, false, 1);
        testRoomPlay(181s, false, 8);
        testLockMagicDeadline();
        testRetryAndNewGame();
        testStageRestart();
        testRestartCancellation();
        int roomNumber = 1;
        for (const std::string name : {"얼음", "화염", "폭풍", "어둠", "거울", "독", "거대화", "시간", "심연", "암전"}) {
            testRoomClearScene(roomNumber++, true, name + " 마법을 획득하였습니다.");
        }
        testRoomClearScene(2, false, "마법 획득 실패 (시간 초과)");
        testRoomPlay(179s, false, 2);
        testHangulKeys();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
