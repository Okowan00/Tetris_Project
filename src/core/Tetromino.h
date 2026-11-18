#pragma once
#include "common/Color.h"

// 떨어지는 블록 하나.
// 원본의 전역 변수 block_shape, block_angle, block_x, block_y 와
// 모양 데이터 block[7][4][4][4] 를 한 클래스로 묶었다.
class Tetromino {
public:
    static constexpr int kOriginalShapes = 7;   // 원본 7종 (I O T J L Z S)
    static constexpr int kGiantT = 7;           // 7번 돌의 방 '거인의 조각' (5칸짜리 큰 T)
    static constexpr int kShapeCount = 8;
    static constexpr int kSize = 4;             // 4x4 격자

    explicit Tetromino(int shape = 0);   // 범위 밖 모양 번호면 std::out_of_range

    int shape() const { return shape_; }
    int angle() const { return angle_; }
    int x() const { return x_; }
    int y() const { return y_; }
    Color color() const { return colorOf(shape_); }

    // 4x4 격자의 (row, col)이 블록 칸인지
    bool cell(int row, int col) const { return shapeCell(shape_, angle_, row, col); }

    // 원본처럼 '옮겨 본 블록'을 만들어 충돌 검사에 넘긴다
    Tetromino moved(int dx, int dy) const;
    Tetromino rotated() const;          // (angle + 1) % 4

    void resetPosition();               // 원본 block_start: x=5, y=-3, angle=0

    static bool shapeCell(int shape, int angle, int row, int col);
    static Color colorOf(int shape);

private:
    int shape_;
    int angle_ = 0;
    int x_ = 0;
    int y_ = 0;

    // 원본 block[7][4][4][4] + 거인의 조각
    static const char kShapes[kShapeCount][4][kSize][kSize];
};
