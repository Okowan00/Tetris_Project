#pragma once
#include <array>
#include <map>
#include <optional>
#include <string>
#include <vector>
#include "common/Color.h"
#include "core/Board.h"
#include "core/Playfield.h"
#include "platform/Console.h"
#include "scene/SpriteView.h"

// 오른쪽 정보창에 보여 줄 내용
struct HudInfo {
    int roomNumber = 1;
    std::string roomTitle;
    std::string curseName;
    std::string curseDescription;
    std::string curseStatus;
    bool curseActive = false;
    int lines = 0;
    int targetLines = 0;
    int score = 0;
    double seconds = 0.0;      // 경과 시간 또는 남은 시간
    bool isCountdown = false;    // true면 seconds가 남은 시간
    int magicSeconds = 0;
    bool magicExpired = false;
};

// 플레이 화면 그리기 담당. 원본의 show_cur_block / erase_cur_block / show_total_block /
// show_next_block / show_gamestat 을 합쳤다.
// 지난 프레임에 그린 칸을 기억해 두고 바뀐 칸만 다시 그려서 깜빡임을 줄인다.
class PlayView {
public:
    static constexpr int kOriginX = 5;    // 원본 ab_x
    static constexpr int kOriginY = 1;    // 원본 ab_y (캐릭터를 그릴 자리가 없을 때)
    static constexpr int kPanelX = 36;    // 오른쪽 정보창 시작 열
    static constexpr int kPanelWidth = 43;
    static constexpr int kStatusY = 17;

    explicit PlayView(Console& console);

    void invalidate();   // 화면을 지운 뒤 호출: 다음 프레임에 전부 다시 그림

    void drawPlayfield(const Playfield& field, Color wallColor, bool showBoard);
    void drawNext(std::optional<int> shape, Color frameColor);   // nullopt면 가려진 상태
    void drawCharacters(double seconds);   // seconds: 애니메이션 진행 시간
    void drawHud(const HudInfo& hud);
    void drawStatus(const std::string& message, Color color);    // 상태 줄에 임시 메시지
    void animateLineClear(const std::vector<int>& rows);         // 원본 check_full_line의 파란 줄 연출

private:
    struct Cell {
        const char* text;
        Color fg;
        Color bg;
        bool operator==(const Cell& other) const { return text == other.text && fg == other.fg && bg == other.bg; }
        bool operator!=(const Cell& other) const { return !(*this == other); }
    };

    static constexpr int kNextSize = 6;   // 테두리 포함 6x6

    using Frame = std::array<std::array<Cell, Board::kCols>, Board::kRows>;

    Console& console_;
    bool showCharacters_;   // 창이 충분히 높으면 판 위에 마녀, 아래에 왕자를 그린다
    int originY_;
    SpriteView witch_;
    SpriteView prince_;
    std::array<std::array<Cell, Board::kCols>, Board::kRows> shown_{};
    std::array<std::array<Cell, kNextSize>, kNextSize> shownNext_{};
    bool valid_ = false;
    bool nextLabelDrawn_ = false;
    std::map<int, std::pair<std::string, Color>> hudCache_;

    static Cell cellFor(CellType type, Color wallColor);
    static Cell blockCell(Color color);
    void drawMagic(const Playfield& field, Frame& frame) const;
    void putCell(int screenX, int screenY, const Cell& cell);
    void hudLine(int y, const std::string& text, Color color);
};
