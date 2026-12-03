#pragma once
#include <string>

struct Rules;
class Playfield;

// 저주가 '무엇을' 하는지 (효과 컴포넌트).
// 효과의 종류와 관계없이 HUD 상태 문구를 제공한다.
//  - 지속 효과: 발동 중인 동안 매 프레임 규칙(Rules)을 바꾼다      → modify()
//  - 순간 효과: 발동하는 순간 한 번 판(Playfield)에 일을 일으킨다 → trigger()
// Curse는 효과 종류를 묻지 않고 두 함수를 모두 부른다 (동적 바인딩).
// 자기 종류가 아닌 함수는 Effect의 기본 구현(아무 일도 안 함)이 실행된다.
class Effect {
public:
    Effect() = default;
    Effect(const Effect&) = delete;                // 다형성 부모: 값 복사·대입으로 인한 슬라이싱 방지
    Effect& operator=(const Effect&) = delete;
    virtual ~Effect() = default;

    virtual std::string activeText() const = 0;   // 발동 중 상태 문구
    virtual void modify(Rules&) const {}          // 기본: 규칙을 바꾸지 않음
    virtual void trigger(Playfield&) {}           // 기본: 판에 아무 일도 하지 않음
};

// 지속 효과는 modify()를 반드시 구현한다 (다시 순수 가상으로 선언)
class RuleEffect : public Effect {
public:
    void modify(Rules& rules) const override = 0;
};

// 순간 효과는 trigger()를 반드시 구현한다
class InstantEffect : public Effect {
public:
    void trigger(Playfield& field) override = 0;
};

// ----- 지속 효과 -----

class NoRotationEffect final : public RuleEffect {
public:
    void modify(Rules& rules) const override;
    std::string activeText() const override { return "회전 불가"; }
};

class GravityEffect final : public RuleEffect {
public:
    explicit GravityEffect(double scale);
    void modify(Rules& rules) const override;
    std::string activeText() const override;
private:
    double scale_;
};

class HideNextEffect final : public RuleEffect {
public:
    void modify(Rules& rules) const override;
    std::string activeText() const override { return "NEXT가 가려짐"; }
};

class InvertInputEffect final : public RuleEffect {
public:
    void modify(Rules& rules) const override;
    std::string activeText() const override { return "좌우 입력 반전"; }
};

class GiantPieceEffect final : public RuleEffect {
public:
    explicit GiantPieceEffect(int percent);
    void modify(Rules& rules) const override;
    std::string activeText() const override;
private:
    int percent_;
};

class TimeLimitEffect final : public RuleEffect {
public:
    explicit TimeLimitEffect(double seconds);
    void modify(Rules& rules) const override;
    std::string activeText() const override;
private:
    double seconds_;
};

class BlackoutEffect final : public RuleEffect {
public:
    void modify(Rules& rules) const override;
    std::string activeText() const override { return "판이 꺼짐, 기억으로 맞춰라"; }
};

// ----- 순간 효과 -----

class ShoveEffect final : public InstantEffect {
public:
    explicit ShoveEffect(int dx);
    void trigger(Playfield& field) override;
    std::string activeText() const override;
private:
    int dx_;
    bool hasMoved_ = false;
};

class PoisonEffect final : public InstantEffect {
public:
    void trigger(Playfield& field) override;
    std::string activeText() const override { return "독 블록이 스며들었다"; }
};

class GarbageRowEffect final : public InstantEffect {
public:
    void trigger(Playfield& field) override;
    std::string activeText() const override { return "바닥이 솟아올랐다"; }
};
