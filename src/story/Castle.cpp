#include "story/Castle.h"
#include <string>
#include "common/GameError.h"

Castle::Castle()
    : rooms_{
        // 목표 줄은 회의록 기믹 표 그대로.
        // 속도·막대 확률은 원본 stage_data 값을 바탕으로 저주와 겹쳐도 버틸 만하게 조정했다.
        { 1, "얼음의 방", Chapter::Rising, 5, 40, 20, Color::SkyBlue,
          "손끝까지 얼어붙어 보거라. 돌리지 못하는 조각으로 무엇을 하겠느냐?", "얼음" },
        { 2, "화염의 방", Chapter::Rising, 6, 38, 18, Color::Red,
          "불길이 치솟으면 조각도 서두르지. 따라올 수 있겠느냐?", "화염" },
        { 3, "폭풍의 방", Chapter::Rising, 7, 35, 18, Color::DarkSkyBlue,
          "이 방의 바람은 언제나 오른쪽으로 분단다. 네 계획도 함께 날아가겠지.", "폭풍" },
        { 4, "어둠의 방", Chapter::Rising, 8, 33, 17, Color::DarkViolet,
          "다음에 무엇이 올지 모르는 채로 쌓아 보거라.", "어둠" },
        { 5, "거울의 방", Chapter::Rising, 8, 30, 16, Color::White,
          "거울 속에서는 왼쪽이 오른쪽이고, 오른쪽이 왼쪽이란다.", "거울" },
        { 6, "독의 방", Chapter::Crisis, 9, 28, 14, Color::Green,
          "쌓을수록 독이 스며든다. 지워 내지 못하면 성 전체가 썩겠지.", "독" },
        { 7, "돌의 방", Chapter::Crisis, 10, 26, 14, Color::DarkYellow,
          "거인의 뼛조각이 섞여 있단다. 크고, 무겁고, 들어갈 자리가 없지.", "거대화" },
        { 8, "시간의 방", Chapter::Crisis, 10, 24, 13, Color::Yellow,
          "모래시계는 이미 뒤집혔다. 120초 안에 문을 열지 못하면 여기서 끝이다.", "시간" },
        { 9, "심연의 방", Chapter::Crisis, 10, 22, 12, Color::DarkBlue,
          "바닥이 너를 삼키러 올라온다. 멈춰 서는 순간 끝이다.", "심연" },
        { 10, "마녀의 방", Chapter::Finale, 12, 22, 11, Color::Violet,
          "마지막이다, 왕자여. 빛이 사라져도 네 기억을 믿을 수 있겠느냐?", "암전" },
    }
{
    validate();
}

const RoomData& Castle::room(int number) const
{
    return rooms_.at(static_cast<std::size_t>(number - 1));
}

void Castle::validate() const
{
    if (rooms_.empty()) throw ConfigError("방 데이터가 비어 있습니다.");
    for (std::size_t i = 0; i < rooms_.size(); ++i) {
        const RoomData& room = rooms_[i];
        const std::string where = "방 " + std::to_string(i + 1) + ": ";
        if (room.number != static_cast<int>(i + 1)) throw ConfigError(where + "방 번호가 순서와 다릅니다.");
        if (room.targetLines <= 0) throw ConfigError(where + "목표 줄은 1 이상이어야 합니다.");
        if (room.speedTicks <= 0) throw ConfigError(where + "낙하 속도는 1 이상이어야 합니다.");
        if (room.stickRate < 0 || room.stickRate > 99) throw ConfigError(where + "막대 확률은 0~99여야 합니다.");
    }
}
