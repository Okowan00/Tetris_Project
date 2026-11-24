#include "app/Game.h"
#include <memory>
#include <random>
#include "scene/Characters.h"
#include "scene/Scene.h"
#include "scene/StoryScenes.h"

Game::Game(Console& console, Audio& audio)
    : console_(console), audio_(audio)
{
    characters::loadAll();
}

void Game::run()
{
    GameContext context{ console_, audio_, castle_, script_, std::mt19937{ std::random_device{}() } };

    std::unique_ptr<Scene> scene = std::make_unique<TitleScene>();
    while (scene) {
        scene = scene->run(context);
    }
}
