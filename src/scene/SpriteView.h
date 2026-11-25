#pragma once
#include "platform/Console.h"
#include "scene/Animation.h"

// 애니메이션 하나를 콘솔의 정해진 자리에 그린다. 글자 한 칸에 위아래 픽셀 2개를 담고,
// 직전 그림과 달라진 칸만 다시 그려서 깜빡임을 줄인다.
class SpriteView {
public:
    SpriteView(Console& console, const Animation& animation, int x, int y);

    void invalidate();            // 화면을 지운 뒤 호출: 다음에 전부 다시 그림
    void draw(double seconds);

private:
    Console& console_;
    const Animation& animation_;
    int x_;
    int y_;
    const Sprite* shown_ = nullptr;   // 화면에 있는 그림 (animation_의 것을 빌려 봄)
};
