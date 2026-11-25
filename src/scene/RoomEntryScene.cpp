#include "scene/RoomEntryScene.h"
#include <algorithm>
#include <chrono>
#include <string>
#include "platform/TextUtil.h"
#include "scene/Characters.h"
#include "scene/DoorArt.h"
#include "scene/PixelCanvas.h"
#include "scene/StoryScenes.h"
#include "scene/StoryView.h"

namespace {
constexpr int kCanvasX = 4;
constexpr int kCanvasWidth = 72;
constexpr int kMaxRows = 32;
constexpr int kBannerRows = 3;             // 방 이름 띠
constexpr int kBannerPadding = 6;
constexpr int kHeaderRows = kBannerRows + 1;
constexpr int kTickMs = 15;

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

// "얼음의 방" → "얼 음 의  방"
std::string spaced(const std::string& s)
{
    std::string result;
    for (std::size_t i = 0; i < s.size();) {
        const auto bytes = static_cast<std::size_t>(text::charAt(s, i).bytes);
        if (!result.empty()) result += ' ';
        result += s.substr(i, bytes);
        i += bytes;
    }
    return result;
}

Color bannerTextColor(Color background)
{
    switch (background) {
    case Color::DarkBlue:
    case Color::DarkViolet:
    case Color::Violet:
        return Color::White;
    default:
        return Color::Black;
    }
}

// 화면 맨 위에 테마색 띠를 깔고 방 이름을 크게 띄워 쓴다
void drawBanner(Console& console, const RoomData& room)
{
    const std::string name = "제 " + std::to_string(room.number) + " 방     " + spaced(room.title);
    const std::string pad(kBannerPadding, ' ');
    const std::string line = pad + name + pad;
    const std::string blank(static_cast<std::size_t>(text::displayWidth(line)), ' ');
    const int x = StoryView::centerX(line);
    const Color color = bannerTextColor(room.themeColor);
    for (int y = 0; y < kBannerRows; ++y) {
        console.print(x, y, y == kBannerRows / 2 ? line : blank, color, room.themeColor);
    }
    console.setColor(Color::Gray, Color::Black);
}
} // namespace

std::unique_ptr<Scene> RoomEntryScene::run(GameContext& context)
{
    using Clock = std::chrono::steady_clock;

    const RoomData& room = context.castle.room(roomNumber_);
    const DoorArt door(roomNumber_);
    const Animation& prince = characters::prince();
    Console& console = context.console;

    console.clear();
    console.drainKeys();

    const int rows = std::min(console.rows() - kHeaderRows, kMaxRows);
    PixelCanvas canvas(console, kCanvasX, kHeaderRows, kCanvasWidth, rows);
    drawBanner(console, room);

    const int doorX = (canvas.width() - door.width()) / 2;
    const int pathX = (canvas.width() - door.path().width()) / 2;
    const int princeX = (canvas.width() - prince.width()) / 2;
    const int insideY = door.height() - prince.height();
    const int startY = std::max(canvas.height() - prince.height(), insideY);
    const EntryTimeline timeline(startY, std::min(startY, insideY + kOpenDistance), insideY);

    const auto start = Clock::now();
    while (true) {
        const double t = std::chrono::duration<double>(Clock::now() - start).count();
        if (timeline.finished(t) || console.pollKey()) break;

        canvas.clear();
        for (int y = door.height(); y < canvas.height(); y += door.path().height()) canvas.draw(door.path(), pathX, y);
        canvas.draw(timeline.door(door, t), doorX, 0);
        if (timeline.princeVisible(t)) canvas.draw(prince.frameAt(t), princeX, timeline.princeY(t));
        canvas.present();
        console.sleepMs(kTickMs);
    }
    console.drainKeys();
    return std::make_unique<RoomIntroScene>(roomNumber_);
}
