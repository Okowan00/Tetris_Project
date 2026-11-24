#include "app/Game.h"
#include <memory>
#include <random>
#include "scene/Characters.h"
#include "scene/DoorArt.h"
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
