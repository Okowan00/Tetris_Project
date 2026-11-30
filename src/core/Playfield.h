#pragma once
#include <random>
#include <vector>
#include "core/Board.h"
#include "core/PieceGenerator.h"
#include "core/Tetromino.h"

// 블록을 판에 고정한 결과
struct LockResult {
    std::vector<int> fullRows;   // 가득 찬 줄 (아직 지우지 않음, 연출 후 clearRows로 지움)
    bool toppedOut = false;      // 천장 위로 삐져나옴
};

// 한 방의 '판 + 떨어지는 블록 + 다음 블록'.
// 원본 main 루프의 이동·회전·낙하·고정 처리를 화면 출력 없이 담당한다.
// 판과 블록을 밖에 직접 내주지 않고, 저주도 아래 공개 함수로만 판을 바꿀 수 있다.
class Playfield {
public:
    Playfield(unsigned seed, int stickRate);

    // generator_가 rng_를 참조하므로 복사하면 엉뚱한 난수 엔진을 가리키게 된다 → 복사 금지
    Playfield(const Playfield&) = delete;
    Playfield& operator=(const Playfield&) = delete;

    const Board& board() const { return board_; }
    const Tetromino& piece() const { return piece_; }
    int nextShape() const { return nextShape_; }
    bool isToppedOut() const { return toppedOut_; }

    // 플레이어 조작
    bool tryMove(int dx);
    bool tryRotate();          // 막히면 좌우로 비켜서 다시 시도 (wall kick)
    bool tryFall();            // 한 칸 내려가면 true, 막혀 있으면 false (= 고정할 차례)

    // 고정 → 연출 → 줄 삭제 → 다음 블록 (원본 merge_block, check_full_line, move_block 일부)
    LockResult lock();
    void clearRows(const std::vector<int>& rows);
    void spawnNext(int giantChance);

    // 저주 효과가 쓰는 조작
    bool shove(int dx);        // 돌풍: 블록을 옆으로 밀기
    void raiseGarbage();       // 침식: 바닥에서 방해 줄 올리기
    bool placePoison();        // 오염: 독 블록 놓기

private:
    bool acceptCandidate(const Tetromino& candidate);

    std::mt19937 rng_;
    PieceGenerator generator_;
    Board board_;
    Tetromino piece_;
    int nextShape_ = 0;
    bool toppedOut_ = false;
};
