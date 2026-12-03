#pragma once
#include <chrono>
#include "platform/Console.h"
#include "scene/PixelCanvas.h"
#include "scene/Sprite.h"

// 픽셀 연출 장면(방 입장, 방 실패, 마지막 공격)이 함께 쓰는 무대.
// 배너 아래 같은 자리에 같은 크기의 캔버스를 깔고, 프레임 시계와 15ms 간격을 관리한다.
// 장면은 Stage를 멤버나 지역 변수로 '가지고' 쓴다 (포함, has-a).
// 만들기 전에 화면이 지워져 있어야 한다 (PixelCanvas와 같다).
class Stage {
public:
    static constexpr int kTickMs = 15;   // 한 프레임 간격 (원본 main 루프의 Sleep(15))

    explicit Stage(Console& console);

    PixelCanvas& canvas() { return canvas_; }
    int top() const;                                  // 캔버스가 시작하는 콘솔 줄 (배너 바로 아래)
    int centerX(int width) const { return (canvas_.width() - width) / 2; }   // 가로 가운데 정렬
    void drawColumn(const Sprite& tile, int fromY);   // 가운데에 fromY부터 바닥까지 세로로 타일을 깐다
    double elapsed() const;                           // 무대를 만든 뒤 흐른 초
    bool nextFrame();                                 // 화면에 내보내고 한 틱 쉰다. 키가 눌렸으면 false

private:
    Console& console_;
    PixelCanvas canvas_;
    std::chrono::steady_clock::time_point start_;
};
