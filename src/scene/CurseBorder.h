#pragma once
#include "common/Color.h"

class Curse;

// 저주 상태에 따라 테두리 색을 정한다.
// 평소 회색, 상시 저주는 테마색, 저주가 발동한 동안은 테마색과 회색으로 깜빡인다.
class CurseBorder {
public:
    explicit CurseBorder(Color themeColor);

    Color colorAt(const Curse& curse, double seconds) const;

private:
    Color themeColor_;
};
