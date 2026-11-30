#include "core/Board.h"

Board::Board()
{
    reset();
}

void Board::reset()
{
    for (int r = 0; r < kRows; ++r) {
        for (int c = 0; c < kCols; ++c) {
            bool wall = (c == 0 || c == kCols - 1 || r == kRows - 1);
            cells_[r][c] = wall ? CellType::Wall : CellType::Empty;
        }
    }
}

CellType Board::at(int row, int col) const
{
    if (col < 0 || col >= kCols || row >= kRows) return CellType::Wall;
    if (row < 0) {
        // 원본은 y가 음수일 때 배열 밖을 읽었다. 판 위쪽 바깥은 벽 사이 빈칸으로 처리
        return (col == 0 || col == kCols - 1) ? CellType::Wall : CellType::Empty;
    }
    return cells_[row][col];
}

bool Board::collides(const Tetromino& piece) const
{
    for (int i = 0; i < Tetromino::kSize; ++i) {
        for (int j = 0; j < Tetromino::kSize; ++j) {
            if (!piece.cell(i, j)) continue;
            if (at(piece.y() + i, piece.x() + j) != CellType::Empty) return true;
        }
    }
    return false;
}

bool Board::merge(const Tetromino& piece)
{
    bool inside = true;
    for (int i = 0; i < Tetromino::kSize; ++i) {
        for (int j = 0; j < Tetromino::kSize; ++j) {
            if (!piece.cell(i, j)) continue;
            int r = piece.y() + i;
            int c = piece.x() + j;
            if (r < 0) {
                inside = false;   // 천장 위로 삐져나옴 → 게임오버
                continue;
            }
            cells_[r][c] = CellType::Block;
        }
    }
    return inside;
}

std::vector<int> Board::fullLines() const
{
    std::vector<int> rows;
    for (int r = 0; r < kPlayRows; ++r) {
        bool full = true;
        for (int c = kFirstCol; c <= kLastCol; ++c) {
            if (cells_[r][c] == CellType::Empty) { full = false; break; }
        }
        if (full) rows.push_back(r);
    }
    return rows;
}

void Board::removeLine(int row)
{
    for (int r = row; r > 0; --r) {
        for (int c = kFirstCol; c <= kLastCol; ++c) cells_[r][c] = cells_[r - 1][c];
    }
    for (int c = kFirstCol; c <= kLastCol; ++c) cells_[0][c] = CellType::Empty;
}

void Board::settle()
{
    for (int c = kFirstCol; c <= kLastCol; ++c) {
        int dst = kPlayRows - 1;   // 다음으로 채울 가장 아래 칸
        for (int r = kPlayRows - 1; r >= 0; --r) {
            if (cells_[r][c] == CellType::Empty) continue;
            const CellType t = cells_[r][c];
            cells_[r][c] = CellType::Empty;
            cells_[dst--][c] = t;
        }
    }
}

bool Board::pushGarbageRow(std::mt19937& rng)
{
    bool overflow = false;
    for (int c = kFirstCol; c <= kLastCol; ++c) {
        if (cells_[0][c] != CellType::Empty) overflow = true;
    }
    for (int r = 0; r < kPlayRows - 1; ++r) {
        for (int c = kFirstCol; c <= kLastCol; ++c) cells_[r][c] = cells_[r + 1][c];
    }
    int hole = kFirstCol + static_cast<int>(rng() % (kLastCol - kFirstCol + 1));
    for (int c = kFirstCol; c <= kLastCol; ++c) {
        cells_[kPlayRows - 1][c] = (c == hole) ? CellType::Empty : CellType::Garbage;
    }
    return !overflow;
}

bool Board::placePoison(std::mt19937& rng)
{
    const int width = kLastCol - kFirstCol + 1;
    int start = static_cast<int>(rng() % width);
    // 무작위 열부터 차례로 보면서, 쌓인 블록 바로 위 빈칸에 놓는다
    for (int k = 0; k < width; ++k) {
        int c = kFirstCol + (start + k) % width;
        int r = 0;
        while (r < kRows && cells_[r][c] == CellType::Empty) ++r;
        int target = r - 1;
        if (target >= 3) {   // 너무 높은 곳(스폰 근처)은 피함
            cells_[target][c] = CellType::Poison;
            return true;
        }
    }
    return false;
}
