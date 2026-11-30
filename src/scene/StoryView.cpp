#include "scene/StoryView.h"
#include <chrono>
#include <string>
#include "platform/TextUtil.h"
#include "scene/Banner.h"

namespace {
constexpr int kScreenWidth = 80;
constexpr int kFrameLeft = 3;
constexpr int kFrameRight = 76;
constexpr int kFrameTop = 1;
constexpr int kFrameBottom = 22;
constexpr int kTypeDelayMs = 18;
constexpr int kAnimationTickMs = 15;
} // namespace

static_assert(StoryView::kBannerRows == banner::kRows, "StoryView와 banner의 띠 높이가 같아야 한다");

void StoryView::banner(const RoomData& room)
{
    banner::draw(console_, 0, banner::roomTitle(room.number, room.title), room.themeColor);
}

StoryView::StoryView(Console& console)
    : console_(console)
{
}

int StoryView::centerX(const std::string& text)
{
    const int x = (kScreenWidth - text::displayWidth(text)) / 2;
    return x < 0 ? 0 : x;
}

void StoryView::beginPage(Color frameColor)
{
    console_.clear();
    const std::string bar(static_cast<std::size_t>(kFrameRight - kFrameLeft - 1), '=');
    console_.print(kFrameLeft, kFrameTop, "+" + bar + "+", frameColor);
    console_.print(kFrameLeft, kFrameBottom, "+" + bar + "+", frameColor);
    for (int y = kFrameTop + 1; y < kFrameBottom; ++y) {
        console_.print(kFrameLeft, y, "|", frameColor);
        console_.print(kFrameRight, y, "|", frameColor);
    }
    console_.flush();
    // 게임 중에 누르던 키가 다음 화면을 바로 넘기지 않도록 잠깐 쉬고 비운다
    console_.sleepMs(250);
    console_.drainKeys();
}

void StoryView::printCentered(int y, const std::string& text, Color color)
{
    console_.print(centerX(text), y, text, color);
}

void StoryView::typeLines(int y, const std::vector<StoryLine>& lines)
{
    bool skip = false;
    for (const StoryLine& line : lines) {
        console_.moveTo(centerX(line.text), y);
        console_.setColor(line.color, Color::Black);
        if (skip) {
            console_.write(line.text);
        } else {
            for (std::size_t i = 0; i < line.text.size();) {
                const text::CharInfo ch = text::charAt(line.text, i);
                console_.write(line.text.substr(i, static_cast<std::size_t>(ch.bytes)));
                i += static_cast<std::size_t>(ch.bytes);
                console_.flush();
                console_.sleepMs(kTypeDelayMs);
                if (console_.pollKey()) {
                    skip = true;
                    console_.write(line.text.substr(i));
                    break;
                }
            }
        }
        console_.flush();
        y += 2;
        if (!skip) console_.sleepMs(150);
    }
    console_.drainKeys();
}

void StoryView::footer(const std::string& text)
{
    printCentered(kFrameBottom - 2, text, Color::DarkGray);
    console_.flush();
}

Input StoryView::waitKey()
{
    return console_.waitKey();
}

Input StoryView::waitKey(std::vector<SpriteView>& characters)
{
    using Clock = std::chrono::steady_clock;
    const auto start = Clock::now();
    while (true) {
        if (const auto in = console_.pollKey()) return *in;
        const double seconds = std::chrono::duration<double>(Clock::now() - start).count();
        for (SpriteView& character : characters) character.draw(seconds);
        console_.sleepMs(kAnimationTickMs);
    }
}
