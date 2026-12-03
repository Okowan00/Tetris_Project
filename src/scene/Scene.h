#pragma once
#include <memory>
#include <random>
#include "platform/Audio.h"
#include "platform/Console.h"
#include "story/Castle.h"
#include "story/PrinceMagic.h"
#include "story/StoryScript.h"

constexpr int kAttackRooms = 9;  // 마지막 연출에 공격 스프라이트가 있는 방은 1~9번이다.

// 여러 장면이 함께 쓰는 것들. Game이 소유하고 장면에는 참조로 빌려준다.
struct GameContext {
    Console& console;
    Audio& audio;
    const Castle& castle;
    const StoryScript& script;
    std::mt19937 seeds;        // 방마다 새 난수 시드를 뽑는 용도
    int score = 0;             // 이번 도전의 누적 점수
    PrinceMagic magic{};       // 이번 도전에서 모은 왕자의 마법
};

// 게임 상태 하나 (타이틀, 프롤로그, 방 입장, 플레이, 클리어, 게임오버, 엔딩).
// run()이 끝나면 다음 장면을 돌려준다. nullptr이면 게임 종료.
// Game은 장면 종류를 모른 채 run()만 반복 호출한다 (상태 패턴).
class Scene {
public:
    Scene() = default;
    Scene(const Scene&) = delete;                  // 다형성 부모: 값 복사·대입으로 인한 슬라이싱 방지
    Scene& operator=(const Scene&) = delete;
    virtual ~Scene() = default;
    virtual std::unique_ptr<Scene> run(GameContext& context) = 0;
};

// 특정 방에 속한 장면들(입장, 인트로, 플레이, 클리어, 실패, 게임오버)의 공통 부모.
// 방 번호를 한 곳에서 관리한다. run()은 정의하지 않으므로 여전히 추상 클래스다.
class RoomScene : public Scene {
protected:
    explicit RoomScene(int roomNumber) : roomNumber_(roomNumber) {}
    const RoomData& room(const GameContext& context) const { return context.castle.room(roomNumber_); }

    const int roomNumber_;   // 생성할 때 정해지고 바뀌지 않는다
};
