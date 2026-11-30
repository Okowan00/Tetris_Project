#pragma once
#include "scene/Scene.h"

// 다음 방으로 들어가는 연출. 왕자가 아래에서 위의 문까지 걸어가 안으로 들어간다.
// 진행은 모든 방이 같고, 문 그림만 방 번호에 따라 바뀐다. 아무 키나 누르면 건너뛴다.
class RoomEntryScene final : public Scene {
public:
    explicit RoomEntryScene(int roomNumber) : roomNumber_(roomNumber) {}
    std::unique_ptr<Scene> run(GameContext& context) override;
private:
    int roomNumber_;
};
