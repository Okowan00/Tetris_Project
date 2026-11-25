#pragma once
#include <memory>
#include <string>
#include <vector>
#include "curse/Effect.h"
#include "curse/Trigger.h"

struct Rules;
class Playfield;

// 마녀의 저주 = 이름 + 발동 조건(Trigger) 1개 + 효과(Effect) 여러 개.
// 상속으로 저주 10종을 각각 만드는 대신 부품을 조합한다(컴포지션).
// 새 저주는 클래스를 늘리지 않고 CurseBook에서 부품 조합만 바꿔 만들 수 있다.
class Curse final {
public:
    Curse(std::string name, std::string description,
          std::unique_ptr<Trigger> trigger, std::vector<std::unique_ptr<Effect>> effects);

    const std::string& name() const { return name_; }
    const std::string& description() const { return description_; }

    // 이번 호출에서 막 발동했으면 true (효과음·연출용)
    bool update(double elapsed, Playfield& field);
    bool onLock(Playfield& field);

    void applyTo(Rules& rules) const;   // 발동 중이면 지속 효과를 규칙에 반영
    bool isActive() const;
    bool isAlert() const;               // 화면에 경고색으로 보여 줄 상태인지
    std::string status() const;

private:
    void fire(Playfield& field);

    std::string name_;
    std::string description_;
    std::unique_ptr<Trigger> trigger_;
    std::vector<std::unique_ptr<Effect>> effects_;  // 실행 및 상태 문구의 등록 순서 유지
    double flashUntil_ = -1.0;   // 순간 효과 문구를 잠깐 보여 줄 시각
    double now_ = 0.0;
};
