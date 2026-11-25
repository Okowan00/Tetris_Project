#include "curse/Curse.h"
#include <utility>
#include "common/GameError.h"

namespace {
constexpr double kFlashSeconds = 1.2;   // 순간 효과(돌풍, 오염, 침식) 문구 표시 시간
}

Curse::Curse(std::string name, std::string description,
             std::unique_ptr<Trigger> trigger, std::vector<std::unique_ptr<Effect>> effects)
    : name_(std::move(name)),
      description_(std::move(description)),
      trigger_(std::move(trigger)),
      effects_(std::move(effects))
{
    if (!trigger_) throw ConfigError("저주 '" + name_ + "'에 발동 조건이 없습니다.");
    if (effects_.empty()) throw ConfigError("저주 '" + name_ + "'에 효과가 없습니다.");
    for (const auto& effect : effects_) {
        if (!effect) throw ConfigError("저주 '" + name_ + "'에 비어 있는 효과가 있습니다.");
    }
}

void Curse::fire(Playfield& field)
{
    for (const auto& effect : effects_) {
        if (auto* instant = dynamic_cast<InstantEffect*>(effect.get())) {
            instant->trigger(field);
        }
    }
    flashUntil_ = now_ + kFlashSeconds;
}

bool Curse::update(double elapsed, Playfield& field)
{
    now_ = elapsed;
    if (!trigger_->update(elapsed)) return false;
    fire(field);
    return true;
}

bool Curse::onLock(Playfield& field)
{
    if (!trigger_->notifyLock()) return false;
    fire(field);
    return true;
}

void Curse::applyTo(Rules& rules) const
{
    if (!trigger_->isActive()) return;
    for (const auto& effect : effects_) {
        if (const auto* rule = dynamic_cast<const RuleEffect*>(effect.get())) {
            rule->modify(rules);
        }
    }
}

bool Curse::isActive() const
{
    return trigger_->isActive();
}

bool Curse::isAlert() const
{
    const bool flashing = now_ < flashUntil_;
    return flashing || (trigger_->isActive() && !trigger_->isPassive());
}

std::string Curse::status() const
{
    std::string effectText;
    for (const auto& effect : effects_) {
        if (!effectText.empty()) effectText += ", ";
        effectText += effect->activeText();
    }

    if (trigger_->isPassive()) return effectText;
    if (trigger_->isActive()) return "[" + name_ + "] " + effectText + trigger_->remainingText();
    if (now_ < flashUntil_) return "[" + name_ + "] " + effectText;
    return "다음 " + name_ + "까지 " + trigger_->waitingText();
}
