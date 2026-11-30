#pragma once
#include <vector>
#include "common/Color.h"
#include "platform/Console.h"
#include "scene/Sprite.h"

// 여러 그림을 겹쳐 그린 뒤 한꺼번에 콘솔로 내보내는 도화지.
// 글자 한 칸에 위아래 픽셀 2개를 담고, 달라진 것이 있을 때만 다시 그린다.
// 만들기 전에 화면이 지워져 있어야 한다.
class PixelCanvas {
public:
    PixelCanvas(Console& console, int x, int y, int width, int rows);

    int width() const { return width_; }
    int height() const { return height_; }

    void clear(Color color = Color::Black);   // 한 색으로 전부 칠한다
    void draw(const Sprite& sprite, int x, int y);   // 투명한 픽셀은 건너뛴다
    void present();

private:
    Console& console_;
    int x_;
    int y_;
    int width_;
    int height_;
    std::vector<Color> pixels_;
    std::vector<Color> shown_;

    std::size_t index(int x, int y) const { return static_cast<std::size_t>(y * width_ + x); }
};
