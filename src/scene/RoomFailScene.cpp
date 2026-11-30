#include "scene/RoomFailScene.h"
#include <algorithm>
#include <chrono>
#include "scene/Banner.h"
#include "scene/Characters.h"
#include "scene/DoorArt.h"
#include "scene/PixelCanvas.h"
#include "scene/StoryScenes.h"

namespace {
// 배치는 RoomEntryScene과 같다 (입장 연출의 마지막 장면에서 이어지도록)
constexpr int kCanvasX = 4;
constexpr int kCanvasWidth = 72;
constexpr int kMaxRows = 32;
constexpr int kHeaderRows = banner::kRows + 1;
constexpr int kTickMs = 15;

// 장면 시간표 (초)
constexpr double kStandSeconds = 1.2;      // 열린 문 안에 서 있는 시간
constexpr double kFallenSeconds = 1.2;     // 쓰러진 뒤 문이 닫히기까지
constexpr double kSlamSeconds = 0.08;      // 반쯤 닫힌 문 (짧을수록 세게 닫힌다)
constexpr double kShakeSeconds = 0.3;      // 닫힌 문이 흔들리는 시간
constexpr double kShakeStepSeconds = 0.05;
constexpr double kClosedSeconds = 1.2;     // 문이 닫힌 뒤 GAME OVER까지
constexpr double kGameOverSeconds = 2.0;   // GAME OVER를 보여 주는 시간

constexpr Color kGameOverColor = Color::Red;
constexpr Color kGrayBannerColor = Color::Gray;

// 시각 t에 왕자와 문이 어떤 상태인지 계산한다
class FailTimeline {
public:
    bool princeStanding(double t) const { return t < fall_; }
    bool princeVisible(double t) const { return t < slam_; }
    bool gameOver(double t) const { return t >= gameOver_; }

    const Sprite& door(const DoorArt& art, double t) const
    {
        if (t < slam_) return art.open();
        if (t < closed_) return art.opening();
        return art.closed(t);
    }

    // 막 닫힌 문이 좌우로 1픽셀씩 흔들린다
    int doorShake(double t) const
    {
        if (t < closed_ || t >= closed_ + kShakeSeconds) return 0;
        return static_cast<int>((t - closed_) / kShakeStepSeconds) % 2 == 0 ? 1 : -1;
    }

private:
    double fall_ = kStandSeconds;
    double slam_ = fall_ + kFallenSeconds;
    double closed_ = slam_ + kSlamSeconds;
    double gameOver_ = closed_ + kClosedSeconds;
};
} // namespace

std::unique_ptr<Scene> RoomFailScene::run(GameContext& context)
{
    using Clock = std::chrono::steady_clock;

    const RoomData& room = context.castle.room(roomNumber_);
    const DoorArt door(roomNumber_);
    const Animation& prince = characters::prince();
    const Sprite fallen = prince.frame("stand").rotatedCounterClockwise().grayscale();
    Console& console = context.console;

    console.clear();
    console.drainKeys();   // 쌓이던 블록을 조작하던 키가 연출을 건너뛰지 않게

    const int rows = std::min(console.rows() - kHeaderRows, kMaxRows);
    PixelCanvas canvas(console, kCanvasX, kHeaderRows, kCanvasWidth, rows);
    const std::string title = banner::roomTitle(room.number, room.title);
    banner::draw(console, 0, title, room.themeColor);

    const int doorX = (canvas.width() - door.width()) / 2;
    const int pathX = (canvas.width() - door.path().width()) / 2;
    const int princeX = (canvas.width() - prince.width()) / 2;
    const int princeY = door.height() - prince.height();          // 입장 연출에서 들어선 자리
    const int fallenX = (canvas.width() - fallen.width()) / 2;
    const int fallenY = door.height() - fallen.height();          // 문 안 바닥에 눕는다
    const FailTimeline timeline;

    auto drawPath = [&](bool gray) {
        const Sprite path = gray ? door.path().grayscale() : door.path();
        for (int y = door.height(); y < canvas.height(); y += path.height()) canvas.draw(path, pathX, y);
    };

    // 1~3. 서 있다 → 쓰러진다 → 문이 닫힌다 (키를 누르면 바로 GAME OVER로)
    const auto start = Clock::now();
    double t = 0.0;
    while (true) {
        t = std::chrono::duration<double>(Clock::now() - start).count();
        if (timeline.gameOver(t) || console.pollKey()) break;

        canvas.clear();
        drawPath(false);
        canvas.draw(timeline.door(door, t), doorX + timeline.doorShake(t), 0);
        if (timeline.princeVisible(t)) {
            if (timeline.princeStanding(t)) canvas.draw(prince.frameAt(t), princeX, princeY);
            else canvas.draw(fallen, fallenX, fallenY);
        }
        canvas.present();
        console.sleepMs(kTickMs);
    }

    // 4. 화면이 회색으로 멈추고 GAME OVER (닫힌 문 그림은 마지막 모습 그대로)
    canvas.clear();
    drawPath(true);
    canvas.draw(door.closed(t).grayscale(), doorX, 0);
    canvas.present();
    banner::draw(console, 0, title, kGrayBannerColor);
    const int doorMiddle = kHeaderRows + door.height() / 4;   // 픽셀 2개가 콘솔 한 줄
    banner::draw(console, doorMiddle - banner::kRows / 2, "G A M E   O V E R", kGameOverColor);
    console.flush();

    console.drainKeys();
    const auto shown = Clock::now();
    while (std::chrono::duration<double>(Clock::now() - shown).count() < kGameOverSeconds) {
        if (console.pollKey()) break;
        console.sleepMs(kTickMs);
    }
    console.drainKeys();
    return std::make_unique<GameOverScene>(roomNumber_, reason_);
}
