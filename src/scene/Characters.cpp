#include "scene/Characters.h"
#include "platform/ResourcePath.h"
#include "scene/AnimationFile.h"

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

void characters::loadAll()
{
    prince();
    princess();
    witch();
}
