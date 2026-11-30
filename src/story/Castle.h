#pragma once
#include <string>
#include <vector>
#include "common/Color.h"

// 이야기의 흐름 (도입 → 전개 → 위기 → 결말)
// 도입은 프롤로그, 결말은 엔딩 장면이 맡고, 방은 아래 세 장 중 하나에 속한다.
enum class Chapter { Rising, Crisis, Finale };

// 마녀의 방 하나 = 스테이지 하나.
// 원본 STAGE 구조체(speed, stick_rate, clear_line)에 스토리 정보를 더했다.
struct RoomData {
    int number = 0;              // 1~10
    std::string title;           // "얼음의 방"
    Chapter chapter = Chapter::Rising;
    int targetLines = 0;         // 원본 clear_line: 이만큼 지우면 봉인문이 열림
    int speedTicks = 0;          // 원본 speed: 한 칸 떨어지는 간격(틱, 1틱 = 15ms)
    int stickRate = 0;           // 원본 stick_rate: 막대가 나올 확률 기준값
    Color themeColor = Color::Gray;
    std::string witchLine;       // 방에 들어갈 때 마녀의 대사
    std::string magicName{};     // 획득 메시지에 쓸 마법 이름
};

// 성 전체(방 10개)의 데이터. 만들 때 값을 검사해서 잘못되면 ConfigError.
class Castle {
public:
    Castle();

    int roomCount() const { return static_cast<int>(rooms_.size()); }
    const RoomData& room(int number) const;   // 1부터. 범위 밖이면 std::out_of_range
    bool isLastRoom(int number) const { return number == roomCount(); }

private:
    std::vector<RoomData> rooms_;
    void validate() const;
};
