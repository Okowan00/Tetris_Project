#include "scene/PlayView.h"
#include <cstdio>
#include <initializer_list>
#include "platform/TextUtil.h"

namespace {
// 칸 하나는 콘솔에서 가로 2칸. 원본은 ■ 문자를 썼지만 콘솔·터미널마다 폭이 달라져서
// 배경색 + 2글자 조합으로 그린다.
const char* const kBlank = "  ";
const char* const kBlock = "[]";
const char* const kPoison = "><";
const char* const kHidden = "??";
} // namespace

PlayView::PlayView(Console& console)
    : con_(console)
{
}

void PlayView::invalidate()
{
    valid_ = false;
    nextLabelDrawn_ = false;
    hudCache_.clear();
}

PlayView::Cell PlayView::blockCell(Color color)
{
    return Cell{ kBlock, Color::Black, color };
}

PlayView::Cell PlayView::cellFor(CellType type, Color wallColor)
{
    switch (type) {
    case CellType::Wall:    return Cell{ kBlank, Color::Black, wallColor };
    case CellType::Block:   return Cell{ kBlock, Color::Black, Color::Gray };       // 원본처럼 쌓이면 회색
    case CellType::Poison:  return Cell{ kPoison, Color::Yellow, Color::DarkGreen };
    case CellType::Garbage: return Cell{ kBlock, Color::Black, Color::DarkGray };
    default:                return Cell{ kBlank, Color::Gray, Color::Black };
    }
}

void PlayView::putCell(int screenX, int screenY, const Cell& cell)
{
    con_.moveTo(screenX, screenY);
    con_.setColor(cell.fg, cell.bg);
    con_.write(cell.text);
}

void PlayView::drawPlayfield(const Playfield& field, Color wallColor, bool showBoard)
{
    const Board& board = field.board();
    const Tetromino& piece = field.piece();
    const bool hidden = !showBoard;
    std::array<std::array<Cell, Board::kCols>, Board::kRows> frame{};

    for (int r = 0; r < Board::kRows; ++r) {
        for (int c = 0; c < Board::kCols; ++c) {
            CellType t = board.at(r, c);
            if (hidden && t != CellType::Wall) t = CellType::Empty;   // 암전: 벽만 남김
            frame[r][c] = cellFor(t, wallColor);
        }
    }

    if (!hidden) {
        for (int i = 0; i < Tetromino::kSize; ++i) {
            for (int j = 0; j < Tetromino::kSize; ++j) {
                if (!piece.cell(i, j)) continue;
                int r = piece.y() + i;
                int c = piece.x() + j;
                if (r < 0 || r >= Board::kRows || c < 0 || c >= Board::kCols) continue;
                frame[r][c] = blockCell(piece.color());
            }
        }
    }

    for (int r = 0; r < Board::kRows; ++r) {
        for (int c = 0; c < Board::kCols; ++c) {
            if (valid_ && frame[r][c] == shown_[r][c]) continue;
            putCell(kOriginX + c * 2, kOriginY + r, frame[r][c]);
            shown_[r][c] = frame[r][c];
        }
    }

    if (!valid_) {
        // 처음 그릴 때 NEXT 칸도 강제로 다시 그리게 비워 둔다
        for (auto& row : shownNext_) row.fill(Cell{ nullptr, Color::Black, Color::Black });
    }
    valid_ = true;
}

void PlayView::drawNext(std::optional<int> shape, Color frameColor)
{
    for (int r = 0; r < kNextSize; ++r) {
        for (int c = 0; c < kNextSize; ++c) {
            Cell cell{ kBlank, Color::Gray, Color::Black };
            bool border = (r == 0 || c == 0 || r == kNextSize - 1 || c == kNextSize - 1);
            if (border) {
                cell = Cell{ kBlank, Color::Black, frameColor };
            } else if (!shape) {
                cell = Cell{ kHidden, Color::DarkGray, Color::Black };
            } else if (Tetromino::shapeCell(*shape, 0, r - 1, c - 1)) {
                cell = blockCell(Tetromino::colorOf(*shape));
            }
            if (cell == shownNext_[r][c]) continue;
            putCell(kPanelX + c * 2, kOriginY + r, cell);
            shownNext_[r][c] = cell;
        }
    }
    if (!nextLabelDrawn_) {
        con_.print(kPanelX + kNextSize * 2 + 2, kOriginY + 2, "NEXT", Color::Gray);
        nextLabelDrawn_ = true;
    }
}

void PlayView::hudLine(int y, const std::string& text, Color color)
{
    auto it = hudCache_.find(y);
    if (it != hudCache_.end() && it->second.first == text && it->second.second == color) return;
    hudCache_[y] = { text, color };

    con_.print(kPanelX, y, text::fit(text, kPanelWidth), color);
}

void PlayView::drawHud(const HudInfo& hud)
{
    char buf[128];
    int y = 8;

    std::snprintf(buf, sizeof(buf), "제 %d 방 : ", hud.roomNumber);
    hudLine(y++, buf + hud.roomTitle, Color::White);
    hudLine(y++, "저주 : " + hud.curseName, Color::Violet);

    auto desc = text::wrap(hud.curseDescription, kPanelWidth - 2);
    for (int i = 0; i < 3; ++i) {
        hudLine(y++, i < static_cast<int>(desc.size()) ? "  " + desc[i] : "", Color::DarkGray);
    }

    std::snprintf(buf, sizeof(buf), "봉인 해제   %2d / %d 줄", hud.lines, hud.targetLines);
    hudLine(y++, buf, Color::SkyBlue);
    std::snprintf(buf, sizeof(buf), "점수        %d", hud.score);
    hudLine(y++, buf, Color::Gray);

    int sec = static_cast<int>(hud.seconds + (hud.countdown ? 0.999 : 0.0));
    if (sec < 0) sec = 0;
    std::snprintf(buf, sizeof(buf), "%s   %02d:%02d",
                  hud.countdown ? "남은 시간" : "경과 시간", sec / 60, sec % 60);
    hudLine(y++, buf, hud.countdown ? Color::Yellow : Color::Gray);

    hudLine(kStatusY, hud.curseStatus, hud.curseActive ? Color::Red : Color::DarkSkyBlue);

    hudLine(19, "<- ->  이동     ^  회전     v  내리기", Color::DarkGray);
    hudLine(20, "Space  떨어뜨리기   P  일시정지   Esc  포기", Color::DarkGray);
}

void PlayView::drawStatus(const std::string& message, Color color)
{
    hudLine(kStatusY, message, color);
    con_.flush();
}

void PlayView::animateLineClear(const std::vector<int>& rows)
{
    // 원본: 가득 찬 줄에 왼쪽부터 파란 □를 10ms 간격으로 찍고, 다시 왼쪽부터 지운다
    const Cell sweep{ kBlank, Color::White, Color::Blue };
    const Cell empty{ kBlank, Color::Gray, Color::Black };

    for (int row : rows) {
        for (const Cell& cell : { sweep, empty }) {
            for (int c = Board::kFirstCol; c <= Board::kLastCol; ++c) {
                putCell(kOriginX + c * 2, kOriginY + row, cell);
                shown_[row][c] = cell;
                con_.flush();
                con_.sleepMs(10);
            }
        }
    }
}
