#include "scene/RoomProgress.h"

RoomProgress::RoomProgress(int& score, int roomNumber, int targetLines)
    : score_(score),
      pointsPerLine_(100 + (roomNumber - 1) * 10),
      targetLines_(targetLines)
{
}

void RoomProgress::recordClearedLines(int count)
{
    score_ += count * pointsPerLine_;
    lines_ += count;
}

bool RoomProgress::isCleared() const
{
    return lines_ >= targetLines_;
}
