#include "core/PieceGenerator.h"
#include "core/Tetromino.h"

PieceGenerator::PieceGenerator(std::mt19937& rng, int stickRate)
    : rng_(rng), stickRate_(stickRate)
{
}

int PieceGenerator::next(int giantChance)
{
    if (giantChance > 0 && static_cast<int>(rng_() % 100) < giantChance) {
        return Tetromino::kGiantT;
    }

    // 원본: i = rand() % 100; if (i <= stick_rate) return 0; return rand() % 6 + 1;
    const int roll = static_cast<int>(rng_() % 100);
    if (roll <= stickRate_) return 0;
    return static_cast<int>(rng_() % 6) + 1;
}
