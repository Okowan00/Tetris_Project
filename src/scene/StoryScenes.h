#pragma once
#include <string>
#include <utility>
#include "scene/Scene.h"

// 플레이 화면을 제외한 이야기 장면들.
// 각 장면은 화면 하나를 보여 주고, 입력에 따라 다음 장면을 정한다.

class TitleScene final : public Scene {
public:
    std::unique_ptr<Scene> run(GameContext& context) override;
};

class RoomSelectScene final : public Scene {      // 원하는 방부터 시작 (연습·발표용)
public:
    std::unique_ptr<Scene> run(GameContext& context) override;
};

class PrologueScene final : public Scene {        // 도입
public:
    std::unique_ptr<Scene> run(GameContext& context) override;
};

class RoomIntroScene final : public Scene {       // 장 제목 + 마녀의 대사 + 저주 안내
public:
    explicit RoomIntroScene(int roomNumber) : roomNumber_(roomNumber) {}
    std::unique_ptr<Scene> run(GameContext& context) override;
private:
    int roomNumber_;
};

class RoomClearScene final : public Scene {      // 봉인 해제 → 다음 방 또는 엔딩
public:
    RoomClearScene(int roomNumber, bool earnedMagic)
        : roomNumber_(roomNumber), earnedMagic_(earnedMagic) {}
    std::unique_ptr<Scene> run(GameContext& context) override;
private:
    int roomNumber_;
    bool earnedMagic_;
};

class GameOverScene final : public Scene {       // 실패 → 다시 도전 또는 타이틀
public:
    GameOverScene(int roomNumber, std::string reason)
        : roomNumber_(roomNumber), reason_(std::move(reason)) {}
    std::unique_ptr<Scene> run(GameContext& context) override;
private:
    int roomNumber_;
    std::string reason_;
};

class EndingScene final : public Scene {          // 결말
public:
    std::unique_ptr<Scene> run(GameContext& context) override;
};
