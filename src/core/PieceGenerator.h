#pragma once
#include <random>

// 다음 블록 모양을 정한다. 원본 make_new_block의 확률 규칙을 그대로 쓰고,
// giantChance(%)가 주어지면 그 확률로 '거인의 조각'을 섞는다.
class PieceGenerator {
public:
    PieceGenerator(std::mt19937& rng, int stickRate);

    int next(int giantChance);

private:
    std::mt19937& rng_;   // 난수 엔진은 Playfield가 소유, 여기서는 빌려 쓴다
    int stickRate_;       // 원본 stage_data[].stick_rate
};
