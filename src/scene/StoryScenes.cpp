#include "scene/StoryScenes.h"
#include <optional>
#include <vector>
#include "curse/CurseBook.h"
#include "platform/TextUtil.h"
#include "scene/Characters.h"
#include "scene/FinalAttackScene.h"
#include "scene/PlayScene.h"
#include "scene/RoomEntryScene.h"
#include "scene/StoryView.h"

namespace {

const char* const kCastleArt[] = {
    R"(     |>                  |>                  |>     )",
    R"(    /_\                 /_\                 /_\    )",
    R"(    |#|_________________|#|_________________|#|    )",
    R"(    |   _    _    _     ___     _    _    _   |    )",
    R"(    |  |_|  |_|  |_|   |   |   |_|  |_|  |_|  |    )",
    R"(    |                  |   |                  |    )",
    R"(    |__________________|___|__________________|    )",
};

bool isChar(const Input& in, char c) { return in.key == Key::Char && in.ch == c; }

} // namespace

// ---------- 타이틀 ----------
std::unique_ptr<Scene> TitleScene::run(GameContext& context)
{
    StoryView view(context.console);
    view.beginPage(Color::DarkViolet);

    int y = 3;
    for (const char* line : kCastleArt) view.printCentered(y++, line, Color::Violet);
    view.printCentered(11, "W I T C H ' S   C A S T L E", Color::White);
    view.printCentered(13, "마녀의 성 - 열 개의 방과 열 개의 저주", Color::Gray);

    const std::string menu[] = {
        "1.  이야기 시작             ",
        "2.  방 선택 (연습 / 발표용)",
        "3.  종료                    ",
    };
    const int menuX = StoryView::centerX(menu[0]);
    for (int i = 0; i < 3; ++i) context.console.print(menuX, 16 + i, menu[i], Color::Yellow);
    view.footer("번호를 누르세요");

    std::vector<SpriteView> cast;
    cast.emplace_back(context.console, characters::prince(), 5, 14);
    cast.emplace_back(context.console, characters::princess(), 60, 14);

    while (true) {
        const Input in = view.waitKey(cast);
        if (isChar(in, '1') || in.key == Key::Enter) {
            context.score = 0;
            context.magic.reset();
            return std::make_unique<PrologueScene>();
        }
        if (isChar(in, '2')) return std::make_unique<RoomSelectScene>();
        if (isChar(in, '3') || isChar(in, 'q') || in.key == Key::Escape) return nullptr;
    }
}

// ---------- 방 선택 ----------
std::unique_ptr<Scene> RoomSelectScene::run(GameContext& context)
{
    StoryView view(context.console);
    view.beginPage(Color::DarkViolet);
    view.printCentered(3, "어느 방으로 들어가시겠습니까?", Color::White);

    const int count = context.castle.roomCount();
    for (int n = 1; n <= count; ++n) {
        const RoomData& room = context.castle.room(n);
        const char key = (n == 10) ? '0' : static_cast<char>('0' + n);
        const std::string line = std::string(1, key) + ".   " + text::fit(room.title, 12)
                               + "저주: " + CurseBook::create(n)->name();
        context.console.print(18, 5 + (n - 1) + (n > 5 ? 1 : 0), line, room.themeColor);
    }
    view.footer("1~9, 0(=10번 방) 키로 선택    Esc 돌아가기");

    while (true) {
        const Input in = view.waitKey();
        if (in.key == Key::Escape) return std::make_unique<TitleScene>();
        if (in.key != Key::Char) continue;
        int n = (in.ch == '0') ? 10 : in.ch - '0';
        if (n >= 1 && n <= count) {
            context.score = 0;
            context.magic.reset();
            return std::make_unique<RoomEntryScene>(n);
        }
    }
}

// ---------- 도입 ----------
std::unique_ptr<Scene> PrologueScene::run(GameContext& context)
{
    StoryView view(context.console);
    view.beginPage(Color::DarkViolet);
    view.typeLines(4, context.script.prologue());
    view.footer("아무 키나 누르면 성 안으로 들어갑니다");
    view.waitKey();
    return std::make_unique<RoomEntryScene>(1);
}

// ---------- 방 입장 ----------
std::unique_ptr<Scene> RoomIntroScene::run(GameContext& context)
{
    const RoomData& room = context.castle.room(roomNumber_);
    StoryView view(context.console);

    // 장(Chapter)이 바뀌는 첫 방이면 장 제목 화면을 먼저 보여 준다
    const bool newChapter = roomNumber_ == 1
        || context.castle.room(roomNumber_ - 1).chapter != room.chapter;
    if (newChapter) {
        view.beginPage(room.themeColor);
        view.printCentered(5, context.script.chapterTitle(room.chapter), Color::White);
        view.typeLines(9, context.script.chapterOpening(room.chapter));
        view.footer("아무 키나 누르세요");
        view.waitKey();
    }

    const auto curse = CurseBook::create(roomNumber_);
    view.beginPage(room.themeColor);
    view.printCentered(3, "제 " + std::to_string(room.number) + " 방", Color::DarkGray);
    view.printCentered(5, room.title, room.themeColor);

    std::vector<StoryLine> lines;
    for (const auto& part : text::wrap("\"" + room.witchLine + "\"", 64)) lines.push_back({ part, Color::Violet });
    lines.push_back({ "", Color::Gray });
    lines.push_back({ "마녀의 저주 : " + curse->name(), Color::Red });
    for (const auto& part : text::wrap(curse->description(), 64)) lines.push_back({ part, Color::Gray });
    lines.push_back({ "봉인을 풀려면 " + std::to_string(room.targetLines) + "줄을 지워야 한다.", Color::SkyBlue });

    view.typeLines(8, lines);
    view.footer("아무 키나 누르면 방에 들어갑니다");
    view.waitKey();
    return std::make_unique<PlayScene>(roomNumber_);
}

// ---------- 방 클리어 ----------
std::unique_ptr<Scene> RoomClearScene::run(GameContext& context)
{
    const RoomData& room = context.castle.room(roomNumber_);
    const bool last = context.castle.isLastRoom(roomNumber_);
    std::optional<std::string> nextTitle;
    if (!last) nextTitle = context.castle.room(roomNumber_ + 1).title;

    StoryView view(context.console);
    view.beginPage(room.themeColor);
    view.typeLines(7, context.script.roomCleared(room, nextTitle));
    view.printCentered(15, earnedMagic_ ? room.magicName + " 마법을 획득하였습니다."
                                        : "마법 획득 실패 (시간 초과)",
                       earnedMagic_ ? Color::SkyBlue : Color::Red);
    view.footer(last ? "아무 키나 누르세요" : "아무 키나 누르면 다음 방으로");
    view.waitKey();

    if (last) return std::make_unique<FinalAttackScene>();
    return std::make_unique<RoomEntryScene>(roomNumber_ + 1);
}

// ---------- 게임오버 ----------
std::unique_ptr<Scene> GameOverScene::run(GameContext& context)
{
    const RoomData& room = context.castle.room(roomNumber_);
    StoryView view(context.console);
    view.beginPage(Color::DarkRed);
    view.printCentered(4, "G A M E   O V E R", Color::Red);
    view.typeLines(7, context.script.roomFailed(room, reason_));
    view.footer("R  다시 도전          Q  타이틀로");

    while (true) {
        const Input in = view.waitKey();
        if (isChar(in, 'r') || in.key == Key::Enter || in.key == Key::Space)
            return std::make_unique<PlayScene>(roomNumber_);
        if (isChar(in, 'q') || in.key == Key::Escape)
            return std::make_unique<TitleScene>();
    }
}

// ---------- 결말 ----------
std::unique_ptr<Scene> EndingScene::run(GameContext& context)
{
    context.audio.play(Sound::Victory);
    StoryView view(context.console);
    view.beginPage(Color::Yellow);
    view.typeLines(4, context.script.ending(context.score));
    view.footer("아무 키나 누르면 타이틀로");
    view.waitKey();
    return std::make_unique<TitleScene>();
}
