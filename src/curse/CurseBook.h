#pragma once
#include <memory>
#include "curse/Curse.h"

// 방 번호(1~10)에 맞는 마녀의 저주를 부품 조합으로 만든다 (팩토리).
// 기획서의 저주 표가 코드로 옮겨진 곳. 없는 방 번호면 ConfigError.
class CurseBook {
public:
    static std::unique_ptr<Curse> create(int roomNumber);
};
