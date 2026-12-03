#pragma once
#include <string>

// 저주가 '언제' 발동하는지 (발동 조건 컴포넌트).
// 같은 발동 조건을 여러 저주가 재사용한다. 예: PeriodicTrigger는 7개 방에서 사용.
class Trigger {
public:
    Trigger() = default;
    Trigger(const Trigger&) = delete;              // 다형성 부모: 값 복사·대입으로 인한 슬라이싱 방지
    Trigger& operator=(const Trigger&) = delete;
    virtual ~Trigger() = default;

    // 시간이 흐를 때 호출. 이번 호출에서 막 발동했으면 true
    virtual bool update(double elapsed) = 0;
    // 블록이 고정될 때 호출. 이번 호출에서 막 발동했으면 true
    virtual bool notifyLock() { return false; }

    virtual bool isActive() const = 0;            // 지금 효과가 걸려 있는지
    virtual bool isPassive() const { return false; }  // 항상 걸려 있는 저주인지
    virtual std::string waitingText() const = 0;  // 다음 발동까지 (예: "7초", "블록 3개")
    virtual std::string remainingText() const { return ""; }  // 발동 중 남은 시간 (예: " (2.3초)")
};

// N초마다 M초 동안 발동. endsOnLock이면 블록을 고정할 때 일찍 풀린다(빙결).
// waitAfterEnd이면 대기 N초를 효과가 끝난 뒤부터 센다(암전).
class PeriodicTrigger final : public Trigger {
public:
    PeriodicTrigger(double period, double duration, bool endsOnLock = false, bool waitAfterEnd = false);

    bool update(double elapsed) override;
    bool notifyLock() override;
    bool isActive() const override { return active_; }
    std::string waitingText() const override;
    std::string remainingText() const override;

private:
    double period_;
    double duration_;
    bool endsOnLock_;
    bool waitAfterEnd_;
    double nextStart_;
    double activeUntil_ = 0.0;
    double now_ = 0.0;
    bool active_ = false;
};

// 블록을 N번 고정할 때마다 한 번 발동 (오염)
class LockCountTrigger final : public Trigger {
public:
    explicit LockCountTrigger(int interval);

    bool update(double) override { return false; }
    bool notifyLock() override;
    bool isActive() const override { return false; }
    std::string waitingText() const override;

private:
    int interval_;
    int locks_ = 0;
};

// 방에 있는 동안 계속 걸려 있음 (거인의 조각, 시한 저주)
class PassiveTrigger final : public Trigger {
public:
    bool update(double) override { return false; }
    bool isActive() const override { return true; }
    bool isPassive() const override { return true; }
    std::string waitingText() const override { return ""; }
};
