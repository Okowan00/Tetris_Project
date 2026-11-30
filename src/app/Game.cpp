#include "app/Game.h"
#include <memory>
#include <random>
#include "scene/Characters.h"
#include "scene/DoorArt.h"
#include "scene/FinalAttackScene.h"
#include "scene/Scene.h"
#include "scene/StoryScenes.h"

Game::Game(Console& console, Audio& audio)
    : console_(console), audio_(audio)
{
    // 그림 파일이 잘못되었으면 게임 도중이 아니라 시작할 때 알린다
    characters::loadAll();
    for (int n = 1; n <= castle_.roomCount(); ++n) DoorArt check(n);
}

void Game::run()
{
    GameContext context{ console_, audio_, castle_, script_, std::mt19937{ std::random_device{}() } };

    std::unique_ptr<Scene> scene = std::make_unique<TitleScene>();
    while (scene) {
        scene = scene->run(context);
    }
}

void Game::runAttackDemo(const std::string& powers)
{
    GameContext context{ console_, audio_, castle_, script_, std::mt19937{ std::random_device{}() } };
    for (std::size_t i = 0; i < static_cast<std::size_t>(kAttackRooms) && i < powers.size(); ++i) {
        if (powers[i] == '1') context.magic.acquire(static_cast<int>(i) + 1);
    }

    FinalAttackScene().run(context);   // 공격 연출만 보고 끝낸다 (이어지는 엔딩 장면은 건너뜀)
}
