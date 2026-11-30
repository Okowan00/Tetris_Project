#include "scene/DoorArt.h"
#include <string>
#include "common/GameError.h"
#include "platform/ResourcePath.h"
#include "scene/AnimationFile.h"

namespace {
std::string fileName(int roomNumber)
{
    return std::string("room") + (roomNumber < 10 ? "0" : "") + std::to_string(roomNumber) + ".txt";
}
} // namespace

DoorArt::DoorArt(int roomNumber)
    : animation_(loadAnimation(resourcePath("sprites/doors/" + fileName(roomNumber)))),
      path_(loadAnimation(resourcePath("sprites/doors/path.txt")))
{
    try {
        opening();
        open();
    } catch (const ConfigError& e) {
        throw ConfigError(fileName(roomNumber) + ": " + e.what());
    }
}
