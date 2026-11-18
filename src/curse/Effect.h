#pragma once
#include <string>

struct Rules;
class Playfield;

// 저주가 '무엇을' 하는지 (효과 컴포넌트).
// 두 종류가 있고, 필요한 쪽만 재정의한다.
//  - 지속 효과: 발동 중인 동안 매 프레임 규칙(Rules)을 바꾼다      → modify()
//  - 순간 효과: 발동하는 순간 한 번 판(Playfield)에 일을 일으킨다 → trigger()
class Effect {
public:
    virtual ~Effect() = default;

    virtual void modify(Rules& rules) const { (void)rules; }
    virtual void trigger(Playfield& field) { (void)field; }
    virtual std::string activeText() const = 0;   // 발동 중 상태 문구
};

// ----- 지속 효과 -----

class NoRotationEffect final : public Effect {           // 빙결
public:
    void modify(Rules& rules) const override;
    std::string activeText() const override { return "회전 불가"; }
};

class GravityEffect final : public Effect {              // 폭주
public:
    explicit GravityEffect(double scale);
    void modify(Rules& rules) const override;
    std::string activeText() const override;
private:
    double scale_;
};

class HideNextEffect final : public Effect {             // 암흑 장막
public:
    void modify(Rules& rules) const override;
    std::string activeText() const override { return "NEXT가 가려짐"; }
};

class InvertInputEffect final : public Effect {          // 반전
public:
    void modify(Rules& rules) const override;
    std::string activeText() const override { return "좌우 입력 반전"; }
};

class GiantPieceEffect final : public Effect {           // 거인의 조각
public:
    explicit GiantPieceEffect(int percent);
    void modify(Rules& rules) const override;
    std::string activeText() const override;
private:
    int percent_;
};

class TimeLimitEffect final : public Effect {            // 시한 저주
public:
    explicit TimeLimitEffect(double seconds);
    void modify(Rules& rules) const override;
    std::string activeText() const override;
private:
    double seconds_;
};

class BlackoutEffect final : public Effect {             // 암전
public:
    void modify(Rules& rules) const override;
    std::string activeText() const override { return "판이 꺼짐, 기억으로 맞춰라"; }
};

// ----- 순간 효과 -----

class ShoveEffect final : public Effect {                // 돌풍
public:
    explicit ShoveEffect(int dx);
    void trigger(Playfield& field) override;
    std::string activeText() const override;
private:
    int dx_;
    bool moved_ = false;
};

class PoisonEffect final : public Effect {               // 오염
public:
    void trigger(Playfield& field) override;
    std::string activeText() const override { return "독 블록이 스며들었다"; }
};

class GarbageRowEffect final : public Effect {           // 침식
public:
    void trigger(Playfield& field) override;
    std::string activeText() const override { return "바닥이 솟아올랐다"; }
};
