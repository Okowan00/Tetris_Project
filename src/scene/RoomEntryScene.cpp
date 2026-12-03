#include "scene/RoomEntryScene.h"
#include <algorithm>
#include <string>
#include "scene/Characters.h"
#include "scene/DoorArt.h"
#include "scene/Stage.h"
#include "scene/StoryScenes.h"
#include "scene/StoryView.h"

namespace {
// 장면 시간표 (초)
constexpr double kWaitSeconds = 0.8;       // 걷기 전
constexpr double kStepSeconds = 0.2;       // 한 걸음
constexpr int kStepPixels = 2;
constexpr double kDoorSeconds = 0.25;      // 문이 반쯤 열려 있는 시간
constexpr double kInsideSeconds = 0.4;     // 문 안에 서 있는 시간
constexpr double kEndSeconds = 0.7;        // 문이 닫힌 뒤
constexpr int kOpenDistance = 6;           // 문 앞 이만큼에서 멈춰 문이 열리기를 기다린다

int stepsFor(int pixels) { return (std::max(pixels, 0) + kStepPixels - 1) / kStepPixels; }

// 시각 t에 왕자가 어디에 있고 문이 어떤 상태인지 계산한다
class EntryTimeline {
public:
    EntryTimeline(int startY, int doorstepY, int insideY)
        : startY_(startY), doorstepY_(doorstepY), insideY_(insideY),
          arrive_(kWaitSeconds + stepsFor(startY - doorstepY) * kStepSeconds),
          opened_(arrive_ + kDoorSeconds),
          inside_(opened_ + stepsFor(doorstepY - insideY) * kStepSeconds),
          closing_(inside_ + kInsideSeconds),
          closed_(closing_ + kDoorSeconds)
    {
    }

    int princeY(double t) const
    {
        if (t < opened_) return walk(startY_, doorstepY_, t - kWaitSeconds);
        return walk(doorstepY_, insideY_, t - opened_);
    }
    bool princeVisible(double t) const { return t < closing_; }
    bool finished(double t) const { return t >= closed_ + kEndSeconds; }

    const Sprite& door(const DoorArt& art, double t) const
    {
        if (t >= opened_ && t < closing_) return art.open();
        if (t >= arrive_ && t < closed_) return art.opening();
        return art.closed(t);
    }

private:
    int startY_;
    int doorstepY_;
    int insideY_;
    double arrive_;    // 문 앞 도착
    double opened_;    // 문이 다 열림
    double inside_;    // 문 안에 들어섬
    double closing_;   // 문이 닫히기 시작
    double closed_;    // 문이 다 닫힘

    static int walk(int from, int to, double seconds)
    {
        if (seconds <= 0.0) return from;
        return std::max(to, from - static_cast<int>(seconds / kStepSeconds) * kStepPixels);
    }
};
} // namespace

std::unique_ptr<Scene> RoomEntryScene::run(GameContext& context)
{
    const RoomData& room = this->room(context);
    const DoorArt door(roomNumber_);
    const Animation& prince = characters::prince();
    Console& console = context.console;

    console.clear();
    console.drainKeys();

    Stage stage(console);
    PixelCanvas& canvas = stage.canvas();
    StoryView(console).banner(room);

    const int doorX = stage.centerX(door.width());
    const int princeX = stage.centerX(prince.width());
    const int insideY = door.height() - prince.height();
    const int startY = std::max(canvas.height() - prince.height(), insideY);
    const EntryTimeline timeline(startY, std::min(startY, insideY + kOpenDistance), insideY);

    while (!timeline.finished(stage.elapsed())) {
        const double t = stage.elapsed();
        canvas.clear();
        stage.drawColumn(door.path(), door.height());
        canvas.draw(timeline.door(door, t), doorX, 0);
        if (timeline.princeVisible(t)) canvas.draw(prince.frameAt(t), princeX, timeline.princeY(t));
        if (!stage.nextFrame()) break;
    }
    console.drainKeys();
    return std::make_unique<RoomIntroScene>(roomNumber_);
}
