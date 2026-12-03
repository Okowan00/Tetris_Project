#include "story/PrinceMagic.h"

void PrinceMagic::acquire(int stageNumber)
{
    if (stageNumber >= 1 && stageNumber <= kStageCount) stages_.set(stageNumber - 1);
}

bool PrinceMagic::has(int stageNumber) const
{
    return stageNumber >= 1 && stageNumber <= kStageCount && stages_.test(stageNumber - 1);
}

std::vector<int> PrinceMagic::acquiredStages() const
{
    std::vector<int> result;
    for (int stage = 1; stage <= kStageCount; ++stage) {
        if (has(stage)) result.push_back(stage);
    }
    return result;
}
