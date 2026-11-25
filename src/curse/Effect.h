#pragma once
#include <string>

struct Rules;
class Playfield;

// 저주가 '무엇을' 하는지 (효과 컴포넌트).
// 효과의 종류와 관계없이 HUD 상태 문구를 제공한다.
//  - 지속 효과: 발동 중인 동안 매 프레임 규칙(Rules)을 바꾼다      → modify()
//  - 순간 효과: 발동하는 순간 한 번 판(Playfield)에 일을 일으킨다 → trigger()
class Effect {
public:
    virtual ~Effect() = default;

    virtual std::string activeText() const = 0;   // 발동 중 상태 문구
};

class RuleEffect : public Effect {
public:
    virtual void modify(Rules& rules) const = 0;
};

class InstantEffect : public Effect {
public:
    virtual void trigger(Playfield& field) = 0;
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
    bool moved_ = false;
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
