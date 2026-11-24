#include "scene/Animation.h"
#include <utility>
#include "common/GameError.h"

Animation::Animation(std::vector<Sprite> frames, std::vector<int> order, double frameSeconds)
    : frames_(std::move(frames)),
      order_(std::move(order)),
      frameSeconds_(frameSeconds)
{
    if (frames_.empty() || order_.empty()) throw ConfigError("애니메이션이 비어 있습니다.");
    if (frameSeconds_ <= 0.0) throw ConfigError("애니메이션 간격은 0보다 커야 합니다.");
    for (const Sprite& frame : frames_) {
        if (frame.width() != frames_.front().width() || frame.height() != frames_.front().height()) {
            throw ConfigError("애니메이션 그림의 크기가 서로 다릅니다.");
        }
    }
    for (int index : order_) {
        if (index < 0 || index >= static_cast<int>(frames_.size())) {
            throw ConfigError("애니메이션 순서에 없는 그림 번호가 있습니다.");
        }
    }
}

const Sprite& Animation::frameAt(double seconds) const
{
    const auto step = static_cast<std::size_t>(seconds > 0.0 ? seconds / frameSeconds_ : 0.0);
    return frames_[static_cast<std::size_t>(order_[step % order_.size()])];
}
