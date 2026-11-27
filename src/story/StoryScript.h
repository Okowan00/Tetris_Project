#pragma once
#include <optional>
#include <string>
#include <vector>
#include "common/Color.h"
#include "story/Castle.h"

// 화면에 보여 줄 대사 한 줄
struct StoryLine {
    std::string text;
    Color color = Color::Gray;
};

// 게임 속 모든 이야기 문장. 장면(Scene) 코드와 분리해 두어
// 문장을 고칠 때 게임 흐름 코드를 건드리지 않아도 된다.
class StoryScript {
public:
    std::vector<StoryLine> prologue() const;                                  // 도입
    std::vector<StoryLine> chapterOpening(Chapter chapter) const;             // 장이 바뀔 때
    std::string chapterTitle(Chapter chapter) const;
    std::vector<StoryLine> roomOpening(const RoomData& room) const;
    std::vector<StoryLine> roomCleared(const RoomData& room,
                                       const std::optional<std::string>& nextRoomTitle) const;   // 마지막 방이면 nullopt
    std::vector<StoryLine> roomFailed(const RoomData& room, const std::string& reason) const;
    std::vector<StoryLine> ending(int score) const;                           // 결말
};
