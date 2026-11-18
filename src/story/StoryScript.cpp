#include "story/StoryScript.h"

std::vector<StoryLine> StoryScript::prologue() const
{
    return {
        { "숲 너머 검은 성에 마녀가 살고 있었다.", Color::Gray },
        { "마녀는 이웃 나라 공주를 성 꼭대기 탑에 가두고,", Color::Gray },
        { "탑으로 가는 열 개의 방마다 저주를 걸어 두었다.", Color::Gray },
        { "", Color::Gray },
        { "마법도, 검술도 없는 평범한 왕자가 홀로 성문 앞에 섰다.", Color::White },
        { "방의 봉인문은 정해진 줄을 지워야만 열린다.", Color::SkyBlue },
    };
}

std::string StoryScript::chapterTitle(Chapter chapter) const
{
    switch (chapter) {
    case Chapter::Rising: return "제1장  성의 아래층";
    case Chapter::Crisis: return "제2장  무너지는 성";
    case Chapter::Finale: return "최종장  마녀의 방";
    }
    return "";
}

std::vector<StoryLine> StoryScript::chapterOpening(Chapter chapter) const
{
    switch (chapter) {
    case Chapter::Rising:
        return {
            { "성문을 지나자 차가운 바람이 왕자를 맞았다.", Color::Gray },
            { "아래층의 다섯 방은 마녀의 장난 같은 저주로 가득하다.", Color::Gray },
        };
    case Chapter::Crisis:
        return {
            { "다섯 번째 봉인이 풀리자 성이 크게 흔들렸다.", Color::Gray },
            { "\"제법이구나. 이제부터는 장난이 아니다.\"", Color::Violet },
            { "벽에서 독이 스미고, 바닥이 무너지기 시작한다.", Color::Red },
        };
    case Chapter::Finale:
        return {
            { "아홉 개의 봉인이 모두 풀렸다.", Color::Gray },
            { "탑 꼭대기, 마녀가 직접 문 앞을 지키고 있다.", Color::Violet },
        };
    }
    return {};
}

std::vector<StoryLine> StoryScript::roomCleared(const RoomData& room,
                                               const std::optional<std::string>& nextRoomTitle) const
{
    if (!nextRoomTitle) {
        return {
            { "마지막 봉인문이 산산이 부서졌다!", Color::Yellow },
            { "마녀의 비명이 성 전체에 울려 퍼진다.", Color::Violet },
        };
    }
    return {
        { "쿠르릉...", Color::DarkGray },
        { room.title + "의 봉인문이 열렸다!", Color::Yellow },
        { "계단 위에서 " + *nextRoomTitle + "의 기운이 느껴진다.", Color::Gray },
    };
}

std::vector<StoryLine> StoryScript::roomFailed(const RoomData& room, const std::string& reason) const
{
    return {
        { reason, Color::Gray },
        { "왕자가 " + room.title + "에서 쓰러졌다...", Color::White },
        { "\"하하하! 거기까지인가, 왕자여.\"", Color::Violet },
    };
}

std::vector<StoryLine> StoryScript::ending(int score) const
{
    return {
        { "열 번째 봉인이 풀리자 성을 덮고 있던 저주가 흩어졌다.", Color::Gray },
        { "탑의 문이 열리고, 공주가 천천히 걸어 나왔다.", Color::White },
        { "\"아무 마법도 없이 여기까지 오셨군요.\"", Color::SkyBlue },
        { "왕자는 끝까지 포기하지 않는 것만으로 마녀의 성을 넘었다.", Color::Gray },
        { "", Color::Gray },
        { "- THE END -", Color::Yellow },
        { "최종 점수  " + std::to_string(score), Color::White },
    };
}
