#include "core/Playfield.h"
#include <initializer_list>

Playfield::Playfield(unsigned seed, int stickRate)
    : rng_(seed),
      generator_(rng_, stickRate),
      piece_(generator_.next(0)),
      nextShape_(generator_.next(0))
{
}

bool Playfield::tryMove(int dx)
{
    const Tetromino moved = piece_.moved(dx, 0);
    if (board_.collides(moved)) return false;
    piece_ = moved;
    return true;
}

bool Playfield::tryRotate()
{
    const Tetromino rotated = piece_.rotated();
    for (int dx : { 0, -1, 1, -2, 2 }) {
        const Tetromino candidate = rotated.moved(dx, 0);
        if (!board_.collides(candidate)) {
            piece_ = candidate;
            return true;
        }
    }
    return false;
}

bool Playfield::tryFall()
{
    const Tetromino down = piece_.moved(0, 1);
    if (board_.collides(down)) return false;
    piece_ = down;
    return true;
}

LockResult Playfield::lock()
{
    LockResult result;
    if (!board_.merge(piece_)) {
        toppedOut_ = true;
        result.toppedOut = true;
        return result;
    }
    result.fullRows = board_.fullLines();
    return result;
}

void Playfield::clearRows(const std::vector<int>& rows)
{
    // rows는 위쪽 줄부터 정렬되어 있어서 차례로 지워도 아래 줄 번호가 바뀌지 않는다
    for (int row : rows) board_.removeLine(row);
}

void Playfield::spawnNext(int giantChance)
{
    piece_ = Tetromino(nextShape_);
    nextShape_ = generator_.next(giantChance);
    if (board_.collides(piece_)) toppedOut_ = true;
}

bool Playfield::shove(int dx)
{
    return tryMove(dx);
}

void Playfield::raiseGarbage()
{
    if (!board_.pushGarbageRow(rng_)) toppedOut_ = true;

    // 판이 한 칸 올라왔으니, 떨어지던 블록이 겹치면 같이 올려 준다
    for (int i = 0; i < Tetromino::kSize && board_.collides(piece_); ++i) {
        piece_ = piece_.moved(0, -1);
    }
    if (board_.collides(piece_)) toppedOut_ = true;
}

bool Playfield::placePoison()
{
    return board_.placePoison(rng_);
}
