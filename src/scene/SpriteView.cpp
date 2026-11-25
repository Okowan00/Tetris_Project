#include "scene/SpriteView.h"

SpriteView::SpriteView(Console& console, const Animation& animation, int x, int y)
    : console_(console),
      animation_(animation),
      x_(x),
      y_(y)
{
}

void SpriteView::invalidate()
{
    shown_ = nullptr;
}

void SpriteView::draw(double seconds)
{
    const Sprite& next = animation_.frameAt(seconds);
    if (&next == shown_) return;

    for (int row = 0; row < next.textRows(); ++row) {
        const int upper = row * 2;
        for (int col = 0; col < next.width(); ++col) {
            const Color top = next.colorAt(col, upper);
            const Color bottom = next.colorAt(col, upper + 1);
            const bool same = shown_ && top == shown_->colorAt(col, upper)
                           && bottom == shown_->colorAt(col, upper + 1);
            if (same) continue;   // 투명한 칸도 검정으로 칠해서 이전 그림을 지운다
            console_.moveTo(x_ + col, y_ + row);
            console_.writeHalfBlock(top, bottom);
        }
    }
    shown_ = &next;
    console_.flush();
}
