#pragma once
#include <optional>

// 이번 프레임에 적용되는 플레이 규칙.
// 방의 기본 규칙에서 출발해, 발동 중인 저주 효과들이 차례로 값을 바꾼다.
// PlayScene은 저주 종류를 몰라도 이 값만 보고 동작한다.
struct Rules {
    bool canRotate = true;               // 빙결: false
    double gravityScale = 1.0;           // 폭주: 2.0
    bool showNext = true;                // 암흑 장막: false
    bool invertHorizontal = false;       // 반전: true
    bool showBoard = true;               // 암전: false
    int giantPieceChance = 0;            // 거인의 조각: 25 (%)
    std::optional<double> timeLimit;     // 시한 저주: 120초
};
