#include "scene/PixelCanvas.h"
#include <algorithm>

PixelCanvas::PixelCanvas(Console& console, int x, int y, int width, int rows)
    : console_(console),
      x_(x),
      y_(y),
      width_(width),
      height_(rows * 2),
      pixels_(static_cast<std::size_t>(width * rows * 2), Color::Black),
      shown_(pixels_)
{
}

void PixelCanvas::clear(Color color)
{
    std::fill(pixels_.begin(), pixels_.end(), color);
}

void PixelCanvas::draw(const Sprite& sprite, int x, int y)
{
    for (int row = 0; row < sprite.height(); ++row) {
        for (int col = 0; col < sprite.width(); ++col) {
            const int px = x + col;
            const int py = y + row;
            if (px < 0 || px >= width_ || py < 0 || py >= height_ || !sprite.isOpaque(col, row)) continue;
            pixels_[index(px, py)] = sprite.colorAt(col, row);
        }
    }
}

void PixelCanvas::present()
{
    if (pixels_ == shown_) return;
    console_.drawPixels(x_, y_, width_, height_ / 2, pixels_);
    console_.flush();
    shown_ = pixels_;
}
