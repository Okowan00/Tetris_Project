#include "scene/Stage.h"
#include <algorithm>
#include "scene/StoryView.h"

namespace {
constexpr int kCanvasX = 4;
constexpr int kCanvasWidth = 72;
constexpr int kMaxRows = 32;
constexpr int kHeaderRows = StoryView::kBannerRows + 1;   // 배너 아래 한 줄 띄움
} // namespace

Stage::Stage(Console& console)
    : console_(console),
      canvas_(console, kCanvasX, kHeaderRows, kCanvasWidth, std::min(console.rows() - kHeaderRows, kMaxRows)),
      start_(std::chrono::steady_clock::now())
{
}

int Stage::top() const
{
    return kHeaderRows;
}

void Stage::drawColumn(const Sprite& tile, int fromY)
{
    const int x = centerX(tile.width());
    for (int y = fromY; y < canvas_.height(); y += tile.height()) canvas_.draw(tile, x, y);
}

double Stage::elapsed() const
{
    return std::chrono::duration<double>(std::chrono::steady_clock::now() - start_).count();
}

bool Stage::nextFrame()
{
    canvas_.present();
    console_.sleepMs(kTickMs);
    return !console_.pollKey();
}
