#pragma once
#include "scene/Scene.h"

// 방 하나를 플레이하는 장면. RoomPlay를 실행하고 결과에 따라 다음 장면을 정한다.
//   클리어 → RoomClearScene, 실패 → RoomFailScene(연출) → GameOverScene, 포기 → TitleScene
class PlayScene final : public Scene {
public:
    explicit PlayScene(int roomNumber) : roomNumber_(roomNumber) {}
    std::unique_ptr<Scene> run(GameContext& context) override;

private:
    int roomNumber_;
};
