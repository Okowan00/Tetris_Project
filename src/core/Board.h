#pragma once
#include <array>
#include <cstdint>
#include <random>
#include <vector>
#include "core/Tetromino.h"

// 판의 한 칸에 무엇이 있는지.
// 원본 total_block은 0/1만 저장했지만, 독·방해 줄을 구분하려고 종류를 둔다.
enum class CellType : std::uint8_t { Empty, Wall, Block, Poison, Garbage };

// 게임 판. 원본 전역 배열 total_block[21][14] 와
// strike_check / merge_block / check_full_line 의 판 처리 부분을 담당한다.
class Board {
public:
    static constexpr int kRows = 21;        // 0~19행: 플레이 영역, 20행: 바닥
    static constexpr int kCols = 14;        // 0열, 13열: 벽
    static constexpr int kPlayRows = 20;
    static constexpr int kFirstCol = 1;
    static constexpr int kLastCol = 12;

    Board();
    void reset();                                   // 원본 init()의 판 초기화

    CellType at(int row, int col) const;            // 판 위쪽 바깥(row < 0)은 빈칸으로 본다
    bool collides(const Tetromino& piece) const;    // 원본 strike_check
    bool merge(const Tetromino& piece);             // 원본 merge_block, 천장 위에 걸치면 false

    std::vector<int> fullLines() const;             // 가득 찬 줄 번호 (위쪽부터)
    void removeLine(int row);                       // 그 줄을 지우고 윗줄을 내림
    void settle();                                  // 떠 있는 칸을 열마다 바닥까지 떨어뜨림

    // 9번 심연의 방: 바닥에서 구멍 한 칸 뚫린 줄이 올라옴. 맨 윗줄이 밀려나면 false
    bool pushGarbageRow(std::mt19937& rng);
    // 6번 독의 방: 빈칸(쌓인 블록 바로 위)에 독 블록 생성
    bool placePoison(std::mt19937& rng);

private:
    std::array<std::array<CellType, kCols>, kRows> cells_{};
};
