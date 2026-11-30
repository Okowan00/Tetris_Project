#include "scene/Characters.h"
#include "platform/ResourcePath.h"
#include <string>
#include <vector>
#include "scene/AnimationFile.h"
#include "scene/Scene.h"

const Animation& characters::prince()
{
    static const Animation animation = loadAnimation(resourcePath("sprites/prince.txt"));
    return animation;
}

const Animation& characters::princess()
{
    static const Animation animation = loadAnimation(resourcePath("sprites/princess.txt"));
    return animation;
}

const Animation& characters::witch()
{
    static const Animation animation = loadAnimation(resourcePath("sprites/witch.txt"));
    return animation;
}

const Animation& characters::attack(int roomNumber)
{
    static const std::vector<Animation> all = [] {
        std::vector<Animation> list;
        for (int n = 1; n <= kAttackRooms; ++n) {
            const std::string name = std::string("sprites/attacks/room") + (n < 10 ? "0" : "") + std::to_string(n) + ".txt";
            list.push_back(loadAnimation(resourcePath(name)));
        }
        return list;
    }();
    return all.at(static_cast<std::size_t>(roomNumber - 1));
}

void characters::loadAll()
{
    prince();
    princess();
    witch();
    attack(1);   // 공격 그림 전부를 읽는다
}
