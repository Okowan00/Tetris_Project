#include "scene/CurseBorder.h"
#include <cmath>
#include "curse/Curse.h"

namespace {
constexpr double kBlinkSeconds = 0.25;
constexpr Color kIdleColor = Color::DarkGray;
} // namespace

CurseBorder::CurseBorder(Color themeColor)
    : themeColor_(themeColor)
{
}

Color CurseBorder::colorAt(const Curse& curse, double seconds) const
{
    if (curse.isAlert()) {
        const bool lit = std::fmod(seconds, kBlinkSeconds * 2.0) < kBlinkSeconds;
        return lit ? themeColor_ : kIdleColor;
    }
    return curse.isActive() ? themeColor_ : kIdleColor;
}
