#include "scene/Banner.h"
#include "platform/TextUtil.h"
#include "scene/StoryView.h"

namespace {
constexpr int kPadding = 6;

Color textColorOn(Color background)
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
} // namespace

namespace banner {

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

std::string roomTitle(int number, const std::string& title)
{
    return "제 " + std::to_string(number) + " 방     " + spaced(title);
}

void draw(Console& console, int y, const std::string& text, Color background)
{
    const std::string pad(kPadding, ' ');
    const std::string line = pad + text + pad;
    const std::string blank(static_cast<std::size_t>(text::displayWidth(line)), ' ');
    const int x = StoryView::centerX(line);
    const Color color = textColorOn(background);
    for (int row = 0; row < kRows; ++row) {
        console.print(x, y + row, row == kRows / 2 ? line : blank, color, background);
    }
    console.setColor(Color::Gray, Color::Black);
}

} // namespace banner
