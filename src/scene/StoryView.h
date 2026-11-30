#pragma once
#include <string>
#include <vector>
#include "common/Color.h"
#include "platform/Console.h"
#include "scene/SpriteView.h"
#include "story/StoryScript.h"

// 이야기 화면을 그리는 도구 모음 (테두리, 가운데 정렬, 한 글자씩 출력).
// 여러 장면이 같은 모양의 화면을 쓰도록 공통 부분을 한곳에 모았다.
class StoryView {
public:
    explicit StoryView(Console& console);

    void beginPage(Color frameColor);                          // 화면 지우고 테두리
    void printCentered(int y, const std::string& text, Color color);
    void typeLines(int y, const std::vector<StoryLine>& lines);   // 키를 누르면 한 번에 출력
    void footer(const std::string& text);
    Input waitKey();
    Input waitKey(std::vector<SpriteView>& characters);   // 기다리는 동안 애니메이션을 돌린다

    static constexpr int kBannerRows = 3;   // banner::kRows와 같아야 한다
    void banner(const RoomData& room);   // 화면 맨 위에 테마색 띠 + "제 N 방  방 이름"

    static int centerX(const std::string& text);

private:
    Console& console_;
};
