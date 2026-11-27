#pragma once
#include <string>
#include <utility>
#include "scene/Scene.h"

// 방에서 실패했을 때의 연출. RoomEntryScene의 마지막 장면(열린 문 안의 왕자)에서 시작한다.
//   왕자가 서 있다 → 회색이 되어 쓰러진다 → 문이 쾅 닫힌다 → 화면이 회색으로 바뀌며 GAME OVER
// 진행은 모든 방이 같고, 문 그림만 방 번호에 따라 바뀐다. 아무 키나 누르면 GAME OVER로 건너뛴다.
// 끝나면 GameOverScene(실패 이유, 다시 도전 / 타이틀)으로 넘어간다.
class RoomFailScene final : public Scene {
public:
    RoomFailScene(int roomNumber, std::string reason)
        : roomNumber_(roomNumber), reason_(std::move(reason)) {}
    std::unique_ptr<Scene> run(GameContext& context) override;
private:
    int roomNumber_;
    std::string reason_;
};
