#include "curse/CurseBook.h"
#include <string>
#include <type_traits>
#include <utility>
#include <vector>
#include "common/GameError.h"

namespace {

// 효과 여러 개를 vector<unique_ptr<Effect>>로 묶어 주는 도우미
template <typename... Effects>
std::vector<std::unique_ptr<Effect>> effects(std::unique_ptr<Effects>... list)
{
    static_assert(((std::is_base_of_v<RuleEffect, Effects> ||
                    std::is_base_of_v<InstantEffect, Effects>) && ...),
                  "A curse effect must implement RuleEffect or InstantEffect");
    std::vector<std::unique_ptr<Effect>> result;
    (result.push_back(std::move(list)), ...);
    return result;
}

std::unique_ptr<Curse> createCurse(std::string name, std::string description,
                                 std::unique_ptr<Trigger> trigger,
                                 std::vector<std::unique_ptr<Effect>> list)
{
    return std::make_unique<Curse>(std::move(name), std::move(description),
                                   std::move(trigger), std::move(list));
}

} // namespace

std::unique_ptr<Curse> CurseBook::create(int roomNumber)
{
    using std::make_unique;

    switch (roomNumber) {
    case 1:
        return createCurse("빙결", "12초마다 최대 4초 동안 회전 불가. 블록을 고정하면 풀린다.",
                         make_unique<PeriodicTrigger>(12.0, 4.0, true),
                         effects(make_unique<NoRotationEffect>()));
    case 2:
        return createCurse("폭주", "10초마다 4초 동안 자동 낙하 속도가 2배가 된다.",
                         make_unique<PeriodicTrigger>(10.0, 4.0),
                         effects(make_unique<GravityEffect>(2.0)));
    case 3:
        return createCurse("돌풍", "8초마다 떨어지는 블록을 오른쪽으로 한 칸 밀어낸다. 막히면 무효.",
                         make_unique<PeriodicTrigger>(8.0, 0.0),
                         effects(make_unique<ShoveEffect>(1)));
    case 4:
        return createCurse("암흑 장막", "12초마다 5초 동안 NEXT 블록이 보이지 않는다.",
                         make_unique<PeriodicTrigger>(12.0, 5.0),
                         effects(make_unique<HideNextEffect>()));
    case 5:
        return createCurse("반전", "12초마다 4초 동안 좌우 방향키가 반대로 움직인다.",
                         make_unique<PeriodicTrigger>(12.0, 4.0),
                         effects(make_unique<InvertInputEffect>()));
    case 6:
        return createCurse("오염", "블록을 4번 고정할 때마다 빈칸에 독 블록이 생긴다. 줄을 지우면 사라진다.",
                         make_unique<LockCountTrigger>(4),
                         effects(make_unique<PoisonEffect>()));
    case 7:
        return createCurse("거인의 조각", "새 블록의 25%가 5칸짜리 큰 T(거인의 조각)로 나온다.",
                         make_unique<PassiveTrigger>(),
                         effects(make_unique<GiantPieceEffect>(25)));
    case 8:
        return createCurse("시한 저주", "120초 안에 목표 줄을 지우지 못하면 실패한다.",
                         make_unique<PassiveTrigger>(),
                         effects(make_unique<TimeLimitEffect>(120.0)));
    case 9:
        return createCurse("침식", "20초마다 바닥에서 구멍 한 칸 뚫린 방해 줄이 올라온다.",
                         make_unique<PeriodicTrigger>(20.0, 0.0),
                         effects(make_unique<GarbageRowEffect>()));
    case 10:
        return createCurse("암전", "12초를 기다린 뒤 4초 동안 게임판 전체가 꺼진다. 쌓인 블록도 떨어지는 블록도 안 보인다.",
                         make_unique<PeriodicTrigger>(12.0, 4.0, false, true),
                         effects(make_unique<BlackoutEffect>()));
    default:
        throw ConfigError("저주가 정의되지 않은 방 번호: " + std::to_string(roomNumber));
    }
}
