#pragma once
#include <string>
#include <vector>
#include "scene/Sprite.h"

// 도트 그림 여러 장을 정해진 순서로 되풀이한다.
// 그림이 없거나, 크기가 서로 다르거나, 순서가 잘못되면 ConfigError.
class Animation {
public:
    struct Frame {
        std::string name;
        Sprite sprite;
    };

    Animation(std::vector<Frame> frames, std::vector<int> order, double frameSeconds);

    int width() const { return frames_.front().sprite.width(); }
    int textRows() const { return frames_.front().sprite.textRows(); }
    int height() const { return frames_.front().sprite.height(); }
    const Sprite& frameAt(double seconds) const;
    const Sprite& frame(const std::string& name) const;   // 없으면 ConfigError

private:
    std::vector<Frame> frames_;
    std::vector<int> order_;       // 보여 줄 그림 번호 순서
    double frameSeconds_;
};
