#include "scene/Sprite.h"
#include <utility>
#include "common/GameError.h"

namespace {
constexpr char kTransparent = '.';

int hexValue(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    return -1;
}
} // namespace

Sprite::Sprite(std::vector<std::string> pixels)
    : pixels_(std::move(pixels))
{
    if (pixels_.empty() || pixels_.front().empty()) throw ConfigError("도트 그림이 비어 있습니다.");
    for (const std::string& row : pixels_) {
        if (row.size() != pixels_.front().size()) throw ConfigError("도트 그림의 줄 길이가 서로 다릅니다.");
        for (char c : row) {
            if (!isPixel(c)) throw ConfigError("도트 그림에 쓸 수 없는 글자가 있습니다.");
        }
    }
}

bool Sprite::isPixel(char c)
{
    return c == kTransparent || hexValue(c) >= 0;
}

char Sprite::pixel(int x, int y) const
{
    if (x < 0 || x >= width() || y < 0 || y >= height()) return kTransparent;
    return pixels_[static_cast<std::size_t>(y)][static_cast<std::size_t>(x)];
}

bool Sprite::isOpaque(int x, int y) const
{
    return pixel(x, y) != kTransparent;
}

Color Sprite::colorAt(int x, int y) const
{
    return isOpaque(x, y) ? static_cast<Color>(hexValue(pixel(x, y))) : Color::Black;
}

Sprite Sprite::rotatedCounterClockwise() const
{
    // 새 그림의 (x, y) ← 원래 그림의 (가로-1-y, x)
    std::vector<std::string> rows(static_cast<std::size_t>(width()), std::string(static_cast<std::size_t>(height()), kTransparent));
    for (int y = 0; y < width(); ++y) {
        for (int x = 0; x < height(); ++x) {
            rows[static_cast<std::size_t>(y)][static_cast<std::size_t>(x)] = pixel(width() - 1 - y, x);
        }
    }
    return Sprite(std::move(rows));
}

Sprite Sprite::grayscale() const
{
    //                          0    1    2    3    4    5    6    7    8    9    a    b    c    d    e    f
    static const char kGray[] = { '0', '8', '8', '8', '8', '8', '8', '7', '8', '7', '7', '7', '7', '7', 'f', 'f' };
    std::vector<std::string> rows = pixels_;
    for (std::string& row : rows) {
        for (char& c : row) {
            if (c != kTransparent) c = kGray[hexValue(c)];
        }
    }
    return Sprite(std::move(rows));
}
