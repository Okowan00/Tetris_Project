#pragma once
#include "scene/Animation.h"

// 방 문 그림 하나. 평소에는 닫힌 문이 방의 특징대로 움직이고, 반쯤 열린 그림과 다 열린 그림이 있다.
// assets/sprites/doors/roomNN.txt에서 읽는다. 필요한 그림이 빠져 있으면 ConfigError.
class DoorArt {
public:
    explicit DoorArt(int roomNumber);

    int width() const { return animation_.width(); }
    int height() const { return animation_.height(); }
    const Sprite& closed(double seconds) const { return animation_.frameAt(seconds); }
    const Sprite& opening() const { return animation_.frame("opening"); }
    const Sprite& open() const { return animation_.frame("open"); }
    const Sprite& path() const { return path_.frameAt(0.0); }   // 문 앞 길 (모든 방 공통)

private:
    Animation animation_;
    Animation path_;
};
