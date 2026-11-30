#pragma once
#include "scene/Animation.h"

// 등장인물의 대기 동작 (assets/sprites의 txt 파일에서 읽는다)
namespace characters {
void loadAll();   // 게임을 시작할 때 모두 읽어서, 잘못된 파일이면 바로 ConfigError

const Animation& prince();
const Animation& princess();
const Animation& witch();
const Animation& attack(int roomNumber);   // 마지막 연출의 방별 공격 (1~kPowerRooms), sprites/attacks/
} // namespace characters
