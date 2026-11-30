#include "scene/FinalAttackScene.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <string>
#include <vector>
#include "scene/Characters.h"
#include "scene/PixelCanvas.h"
#include "scene/StoryScenes.h"
#include "scene/StoryView.h"

namespace {
// 화면 배치는 RoomEntryScene과 같다
constexpr int kCanvasX = 4;
constexpr int kCanvasWidth = 72;
constexpr int kMaxRows = 32;
constexpr int kHeaderRows = StoryView::kBannerRows + 1;
constexpr int kTickMs = 15;
constexpr double kPi = 3.14159265358979;

// 공격 하나의 시간표 (초). 합이 kAttackSeconds = 4초
constexpr double kChargeSeconds = 1.0;   // 왕자 위로 기가 모인다
constexpr double kFlySeconds = 0.9;      // 탄환이 마녀에게 날아간다
constexpr double kFlashSeconds = 0.25;   // 맞는 순간 화면이 번쩍인다
constexpr double kBurstSeconds = 1.25;   // 입자가 터지고 마녀가 흔들린다
constexpr double kRestSeconds = 0.6;     // 남은 입자가 떨어진다
constexpr double kAttackSeconds = kChargeSeconds + kFlySeconds + kFlashSeconds + kBurstSeconds + kRestSeconds;

constexpr double kStartSeconds = 0.8;    // 첫 공격 전
constexpr double kEndSeconds = 0.8;      // 마지막 공격 뒤

constexpr int kChargeDots = 12;
constexpr double kChargeRadius = 22.0;
constexpr int kTrailDots = 5;
constexpr int kBurstDots = 20;
constexpr double kGravity = 40.0;        // 폭발 입자가 떨어지는 가속도 (픽셀/초²)

// 한 색으로 채운 size×size 점
Sprite dot(Color color, int size)
{
    const char c = "0123456789abcdef"[static_cast<int>(color)];
    return Sprite(std::vector<std::string>(static_cast<std::size_t>(size), std::string(static_cast<std::size_t>(size), c)));
}

// 방 하나의 테마색으로 만든 입자 그림
struct Particles {
    Sprite big, small, whiteBig, whiteSmall;
    explicit Particles(Color theme)
        : big(dot(theme, 2)), small(dot(theme, 1)), whiteBig(dot(Color::White, 2)), whiteSmall(dot(Color::White, 1)) {}
    const Sprite& pick(int i, bool large) const
    {
        if (i % 3 == 0) return large ? whiteBig : whiteSmall;
        return large ? big : small;
    }
};

int px(double v) { return static_cast<int>(std::lround(v)); }
} // namespace

std::unique_ptr<Scene> FinalAttackScene::run(GameContext& context)
{
    using Clock = std::chrono::steady_clock;

    std::vector<int> rooms;   // 힘을 얻은 방 번호, 작은 번호부터
    for (int n = 1; n <= kPowerRooms; ++n) {
        if (context.powers[static_cast<std::size_t>(n - 1)]) rooms.push_back(n);
    }
    if (rooms.empty()) return std::make_unique<EndingScene>();

    Console& console = context.console;
    StoryView view(console);
    const Animation& witch = characters::witch();
    const Animation& prince = characters::prince();

    console.clear();
    console.drainKeys();

    const int rows = std::min(console.rows() - kHeaderRows, kMaxRows);
    PixelCanvas canvas(console, kCanvasX, kHeaderRows, kCanvasWidth, rows);

    const int witchX = (canvas.width() - witch.width()) / 2;
    const int princeX = (canvas.width() - prince.width()) / 2;
    const int princeY = std::max(canvas.height() - prince.height(), witch.height());
    const double centerX = canvas.width() / 2.0;
    const double hitY = witch.height() / 2.0;   // 탄환이 마녀에게 닿는 높이 (가운데)
    const int count = static_cast<int>(rooms.size());
    const double total = kStartSeconds + count * kAttackSeconds + kEndSeconds;

    std::vector<Particles> particles;
    for (int room : rooms) particles.emplace_back(context.castle.room(room).themeColor);

    int bannerShown = -1;
    const auto start = Clock::now();
    while (true) {
        const double t = std::chrono::duration<double>(Clock::now() - start).count();
        if (t >= total || console.pollKey()) break;

        const double attackT = t - kStartSeconds;
        if (attackT < 0.0) {   // 첫 공격 전: 둘이 마주 서 있다
            canvas.clear();
            canvas.draw(witch.frameAt(t), witchX, 0);
            canvas.draw(prince.frameAt(t), princeX, princeY);
            canvas.present();
            console.sleepMs(kTickMs);
            continue;
        }

        const int index = std::min(static_cast<int>(attackT / kAttackSeconds), count - 1);
        const RoomData& room = context.castle.room(rooms[static_cast<std::size_t>(index)]);
        const Particles& dots = particles[static_cast<std::size_t>(index)];
        const Animation& attack = characters::attack(room.number);
        if (index != bannerShown) {
            view.banner(room);
            console.flush();
            bannerShown = index;
        }

        double local = attackT - index * kAttackSeconds;
        const double spawnX = centerX;
        const double spawnY = princeY - attack.height() / 2.0 - 1;   // 왕자 머리 위
        auto drawBullet = [&](double cx, double cy) {
            canvas.draw(attack.frameAt(local), px(cx - attack.width() / 2.0), px(cy - attack.height() / 2.0));
        };

        int shake = 0;            // 화면 흔들림 (가로 픽셀)
        bool witchVisible = true;
        canvas.clear();

        if (local < kChargeSeconds) {
            // 1. 기 모으기: 입자가 빙글 돌며 탄환 자리로 모이고, 끝 무렵 탄환이 깜빡이며 생긴다
            const double p = local / kChargeSeconds;
            for (int i = 0; i < kChargeDots; ++i) {
                const double angle = 2 * kPi * i / kChargeDots + p * 3.0;
                const double r = kChargeRadius * (1.0 - p);
                canvas.draw(dots.pick(i, r > 8), px(spawnX + std::cos(angle) * r), px(spawnY + std::sin(angle) * r * 0.6));
            }
            if (p > 0.6 && static_cast<int>(local / 0.06) % 2 == 0) drawBullet(spawnX, spawnY);
        } else if ((local -= kChargeSeconds) < kFlySeconds) {
            // 2. 발사: 점점 빨라지며 날아가고 뒤에 잔상이 남는다
            auto yAt = [&](double p) { p = std::max(p, 0.0); return spawnY - (spawnY - hitY) * p * p; };
            const double p = local / kFlySeconds;
            for (int k = kTrailDots; k >= 1; --k) {
                const double ty = yAt(p - k * 0.05) + attack.height() / 2.0;
                canvas.draw(dots.pick(k, k <= 2), px(spawnX - (k <= 2 ? 1 : 0)), px(ty));
            }
            drawBullet(spawnX, yAt(p));
        } else if ((local -= kFlySeconds) < kFlashSeconds) {
            // 3. 명중: 흰색 → 테마색으로 화면이 번쩍인다
            canvas.clear(local < kFlashSeconds / 3 ? Color::White : room.themeColor);
        } else {
            // 4~5. 폭발: 맞은 곳에서 입자가 사방으로 터졌다가 떨어진다
            local -= kFlashSeconds;
            for (int i = 0; i < kBurstDots; ++i) {
                const double angle = 2 * kPi * i / kBurstDots + (i % 2) * 0.15;
                const double speed = 28.0 + (i * 7 % 5) * 6.0;
                const double x = centerX + std::cos(angle) * speed * local;
                const double y = hitY + std::sin(angle) * speed * 0.6 * local + kGravity * local * local;
                canvas.draw(dots.pick(i, local < 0.6), px(x), px(y));
            }
            if (local < kBurstSeconds) {
                const double fade = 1.0 - local / kBurstSeconds;
                shake = static_cast<int>(local / 0.05) % 2 == 0 ? px(2 * fade) : -px(2 * fade);
                witchVisible = local > 0.7 || static_cast<int>(local / 0.08) % 2 == 1;
            }
        }

        if (witchVisible) canvas.draw(witch.frameAt(t), witchX + shake, 0);
        canvas.draw(prince.frameAt(t), princeX + shake / 2, princeY);
        canvas.present();
        console.sleepMs(kTickMs);
    }
    console.drainKeys();
    return std::make_unique<EndingScene>();
}
