#pragma once
#include "scene/Scene.h"

// 마지막 연출. 1~9번 방 중 힘을 얻은 방(GameContext::powers)의 공격을 번호 순서대로 보여 준다.
// 왕자가 아래에서 쏜 탄환이 위의 마녀에게 날아가 맞고, 마녀가 깜빡인다. 아무 키나 누르면 건너뛴다.
// 끝나면 엔딩으로 간다. 얻은 힘이 하나도 없으면 바로 엔딩.
class FinalAttackScene final : public Scene {
public:
    std::unique_ptr<Scene> run(GameContext& context) override;
};
