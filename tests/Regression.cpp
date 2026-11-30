#include <iostream>
#include <cstddef>
#include <iterator>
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
#include "scene/RoomPlay.h"
#include "scene/RoomProgress.h"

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
}

Rules rulesFor(const Curse& curse)
{
    Rules rules;
    curse.applyTo(rules);
    return rules;
}

template <typename T>
void testTimedRule(int room, double period, double duration, T Rules::*member, T activeValue,
                   bool endsOnLock = false)
{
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
    check(curse->update(2 * period, field) && rulesFor(*curse).*member == activeValue,
          "Timed rule reactivates");
    check(!curse->update(2 * period + duration, field) &&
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
    testTimedRule(10, 12.0, 4.0, &Rules::showBoard, false);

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

class ScriptedConsole final : public Console {
public:
    void moveTo(int x, int y) override
    {
        x_ = x;
        y_ = y;
    }
    void setColor(Color, Color) override {}
    void clear() override {}
    void write(const std::string& text) override
    {
        if (x_ != PlayView::kPanelX) return;
        if (y_ == 13) lineHud = text;
        if (y_ == 14) scoreHud = text;
    }

    std::optional<Input> pollKey() override
    {
        // The first read ends drainKeys, the next reads feed the game loop.
        static constexpr Key script[] = {
            Key::Left, Key::Left, Key::Left, Key::Left, Key::Space, Key::Space,
            Key::Right, Key::Right, Key::Right, Key::Right, Key::Space
        };
        if (draining_) {
            draining_ = false;
            return std::nullopt;
        }
        if (next_ == std::size(script)) return std::nullopt;
        return Input{script[next_++]};
    }

    std::string lineHud;
    std::string scoreHud;

private:
    int x_ = 0;
    int y_ = 0;
    std::size_t next_ = 0;
    bool draining_ = true;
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

void testRoomPlay()
{
    RoomData room;
    room.number = 1;
    room.targetLines = 1;
    room.speedTicks = 10;
    room.stickRate = 99;
    ScriptedConsole console;
    SilentAudio audio;
    int score = 250;
    RoomPlay play(console, audio, room, 42, score);
    check(play.run() == RoomPlay::Outcome::Cleared && score == 350, "Room clears and adds score");
    check(console.lineHud.find("1 / 1") != std::string::npos &&
              console.scoreHud.find("350") != std::string::npos, "Final HUD shows progress");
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
        testRoomPlay();
        testHangulKeys();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
