#include "curse/Effect.h"
#include <algorithm>
#include <cstdio>
#include "common/GameError.h"
#include "core/Playfield.h"
#include "core/Rules.h"

void NoRotationEffect::modify(Rules& rules) const
{
    rules.canRotate = false;
}

GravityEffect::GravityEffect(double scale)
    : scale_(scale)
{
    if (scale <= 0.0) throw ConfigError("GravityEffect: 배율은 0보다 커야 합니다.");
}

void GravityEffect::modify(Rules& rules) const
{
    rules.gravityScale *= scale_;
}

std::string GravityEffect::activeText() const
{
    char buf[48];
    std::snprintf(buf, sizeof(buf), "낙하 속도 %.0f배", scale_);
    return buf;
}

void HideNextEffect::modify(Rules& rules) const
{
    rules.showNext = false;
}

void InvertInputEffect::modify(Rules& rules) const
{
    rules.invertHorizontal = !rules.invertHorizontal;
}

GiantPieceEffect::GiantPieceEffect(int percent)
    : percent_(percent)
{
    if (percent < 0 || percent > 100) throw ConfigError("GiantPieceEffect: 확률은 0~100이어야 합니다.");
}

void GiantPieceEffect::modify(Rules& rules) const
{
    rules.giantPieceChance = std::max(rules.giantPieceChance, percent_);
}

std::string GiantPieceEffect::activeText() const
{
    return "새 블록의 " + std::to_string(percent_) + "%가 거인의 조각";
}

TimeLimitEffect::TimeLimitEffect(double seconds)
    : seconds_(seconds)
{
    if (seconds <= 0.0) throw ConfigError("TimeLimitEffect: 제한 시간은 0보다 커야 합니다.");
}

void TimeLimitEffect::modify(Rules& rules) const
{
    rules.timeLimit = rules.timeLimit ? std::min(*rules.timeLimit, seconds_) : seconds_;
}

std::string TimeLimitEffect::activeText() const
{
    return "모래시계가 흐르고 있다";
}

void BlackoutEffect::modify(Rules& rules) const
{
    rules.showBoard = false;
}

ShoveEffect::ShoveEffect(int dx)
    : dx_(dx)
{
    if (dx == 0) throw ConfigError("ShoveEffect: 미는 칸 수는 0이 아니어야 합니다.");
}

void ShoveEffect::trigger(Playfield& field)
{
    hasMoved_ = field.shove(dx_);
}

std::string ShoveEffect::activeText() const
{
    return hasMoved_ ? "블록이 밀려났다" : "벽에 막혀 버텼다";
}

void PoisonEffect::trigger(Playfield& field)
{
    field.placePoison();
}

void GarbageRowEffect::trigger(Playfield& field)
{
    field.raiseGarbage();
}
