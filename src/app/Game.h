#pragma once
#include <string>
#include "platform/Audio.h"
#include "platform/Console.h"
#include "story/Castle.h"
#include "story/StoryScript.h"

// 게임 전체를 시작하고 장면을 차례로 실행한다.
// 장면 종류를 알 필요 없이 '현재 장면이 돌려준 다음 장면'을 실행할 뿐이다.
class Game {
public:
    Game(Console& console, Audio& audio);
    void run();
    void runAttackDemo(const std::string& powers);   // "101100000" 같은 힘 배열로 마지막 연출만 보기 (확인용)

private:
    Console& console_;
    Audio& audio_;
    Castle castle_;          // 만들 때 데이터 검사 (잘못되면 ConfigError)
    StoryScript script_;
};
