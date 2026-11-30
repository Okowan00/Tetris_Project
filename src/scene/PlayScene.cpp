#include "scene/PlayScene.h"
#include "scene/RoomFailScene.h"
#include "scene/RoomPlay.h"
#include "scene/StoryScenes.h"

std::unique_ptr<Scene> PlayScene::run(GameContext& context)
{
    const RoomData& room = context.castle.room(roomNumber_);
    const int scoreAtEntry = context.score;

    RoomPlay play(context.console, context.audio, room, context.seeds(), context.score);
    switch (play.run()) {
    case RoomPlay::Outcome::Cleared:
        if (play.earnedMagic()) context.magic.acquire(roomNumber_);
        return std::make_unique<RoomClearScene>(roomNumber_, play.earnedMagic());
    case RoomPlay::Outcome::Failed:
        context.score = scoreAtEntry;   // 다시 도전하면 이 방에서 얻은 점수는 취소
        return std::make_unique<RoomFailScene>(roomNumber_, play.failReason());
    case RoomPlay::Outcome::Restart:
        context.score = scoreAtEntry;
        return std::make_unique<PlayScene>(roomNumber_);
    case RoomPlay::Outcome::Quit:
        break;
    }
    return std::make_unique<TitleScene>();
}
