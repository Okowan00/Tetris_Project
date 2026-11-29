#pragma once
#include <bitset>
#include <vector>

// 한 게임 동안 왕자가 획득한 방의 마법. 마법 ID는 방 번호(1~10)다.
class PrinceMagic {
public:
    void reset() { stages_.reset(); }
    void acquire(int stageNumber);

    bool has(int stageNumber) const;
    int count() const { return static_cast<int>(stages_.count()); }
    std::vector<int> acquiredStages() const;   // 방 번호 오름차순

private:
    static constexpr int kStageCount = 10;
    std::bitset<kStageCount> stages_;
};
