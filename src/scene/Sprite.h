#pragma once
#include <string>
#include <vector>
#include "common/Color.h"

// 도트 그림 하나. 글자 하나가 픽셀 하나다.
//  '.' = 투명, 16진수 0~f = 콘솔 16색 번호(Color)
// 크기가 어긋나거나 모르는 글자가 있으면 ConfigError.
class Sprite {
public:
    explicit Sprite(std::vector<std::string> pixels);

    static bool isPixel(char c);          // 그림에 쓸 수 있는 글자인지

    int width() const { return static_cast<int>(pixels_.front().size()); }
    int height() const { return static_cast<int>(pixels_.size()); }
    int textRows() const { return (height() + 1) / 2; }   // 콘솔 한 줄에 위아래 픽셀 2개

    bool isOpaque(int x, int y) const;    // 범위 밖은 투명
    Color colorAt(int x, int y) const;    // 투명하면 Black

    // 그림 파일을 늘리지 않고 연출용으로 바꿔 쓰는 그림
    Sprite rotatedCounterClockwise() const;   // 반시계 방향 90도 (가로세로가 바뀐다)
    Sprite grayscale() const;             // 밝기만 남긴 회색조 (검정·진회색·회색·흰색)

private:
    std::vector<std::string> pixels_;

    char pixel(int x, int y) const;
};
