#pragma once
#include <vector>
#include "scene/Sprite.h"

// 도트 그림 여러 장을 정해진 순서로 되풀이한다.
// 그림이 없거나, 크기가 서로 다르거나, 순서가 잘못되면 ConfigError.
class Animation {
public:
    Animation(std::vector<Sprite> frames, std::vector<int> order, double frameSeconds);

    int width() const { return frames_.front().width(); }
    int textRows() const { return frames_.front().textRows(); }
    const Sprite& frameAt(double seconds) const;

private:
    std::vector<Sprite> frames_;
    std::vector<int> order_;       // 보여 줄 그림 번호 순서
    double frameSeconds_;
};
