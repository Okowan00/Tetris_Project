#include "scene/PlayView.h"
#include <cstdio>
#include <initializer_list>
#include "platform/TextUtil.h"
#include "scene/Characters.h"

namespace {
// 칸 하나는 콘솔에서 가로 2칸. 원본은 ■ 문자를 썼지만 콘솔·터미널마다 폭이 달라져서
// 배경색 + 2글자 조합으로 그린다.
const char* const kBlank = "  ";
const char* const kBlock = "[]";
const char* const kPoison = "><";
const char* const kHidden = "??";
const char* const kMagic = " *";
constexpr bool kMagicEnabled = false;   // true로 바꾸면 마법 가루가 나온다
constexpr int kMagicRows = 6;   // 마녀의 마법이 보이는 높이
constexpr int kCenterX = PlayView::kOriginX + Board::kCols;   // 판의 가운데 (칸 하나가 가로 2칸)
} // namespace

PlayView::PlayView(Console& console)
    : console_(console),
      showCharacters_(console.rows() >= characters::witch().textRows() + Board::kRows + characters::prince().textRows()),
      originY_(showCharacters_ ? characters::witch().textRows() : kOriginY),
      witch_(console, characters::witch(), kCenterX - characters::witch().width() / 2, 0),
      prince_(console, characters::prince(), kCenterX - characters::prince().width() / 2, originY_ + Board::kRows)
{
}

void PlayView::invalidate()
{
    valid_ = false;
    nextLabelDrawn_ = false;
    hudCache_.clear();
    witch_.invalidate();
    prince_.invalidate();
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
    console_.moveTo(screenX, screenY);
    console_.setColor(cell.fg, cell.bg);
    console_.write(cell.text);
}

void PlayView::drawCharacters(double seconds)
{
    if (!showCharacters_) return;
    witch_.draw(seconds);
    prince_.draw(seconds);
}

// 블록이 막 떨어질 때 마녀와 블록 사이의 빈칸에 마법 가루를 뿌린다
void PlayView::drawMagic(const Playfield& field, Frame& frame) const
{
    const int top = field.piece().y();
    if (top > kMagicRows) return;
    for (int r = 0; r < top; ++r) {
        for (int c = Board::kCols / 2 - 1; c <= Board::kCols / 2; ++c) {
            if ((r + c + top) % 2 != 0 || field.board().at(r, c) != CellType::Empty) continue;
            frame[r][c] = Cell{ kMagic, r % 2 == 0 ? Color::Violet : Color::Yellow, Color::Black };
        }
    }
}

void PlayView::drawPlayfield(const Playfield& field, Color wallColor, bool showBoard)
{
    const Board& board = field.board();
    const Tetromino& piece = field.piece();
    const bool hidden = !showBoard;
    Frame frame{};

    for (int r = 0; r < Board::kRows; ++r) {
        for (int c = 0; c < Board::kCols; ++c) {
            CellType t = board.at(r, c);
            if (hidden && t != CellType::Wall) t = CellType::Empty;   // 암전: 벽만 남김
            frame[r][c] = cellFor(t, wallColor);
        }
    }

    if (!hidden) {
        if constexpr (kMagicEnabled) {
            if (showCharacters_) drawMagic(field, frame);
        }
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
            putCell(kOriginX + c * 2, originY_ + r, frame[r][c]);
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
            putCell(kPanelX + c * 2, originY_ + r, cell);
            shownNext_[r][c] = cell;
        }
    }
    if (!nextLabelDrawn_) {
        console_.print(kPanelX + kNextSize * 2 + 2, originY_ + 2, "NEXT", Color::Gray);
        nextLabelDrawn_ = true;
    }
}

void PlayView::hudLine(int y, const std::string& text, Color color)
{
    auto it = hudCache_.find(y);
    if (it != hudCache_.end() && it->second.first == text && it->second.second == color) return;
    hudCache_[y] = { text, color };

    console_.print(kPanelX, y + originY_ - kOriginY, text::fit(text, kPanelWidth), color);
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

    int sec = static_cast<int>(hud.seconds + (hud.isCountdown ? 0.999 : 0.0));
    if (sec < 0) sec = 0;
    std::snprintf(buf, sizeof(buf), "%s   %02d:%02d",
                  hud.isCountdown ? "남은 시간" : "경과 시간", sec / 60, sec % 60);
    hudLine(y++, buf, hud.isCountdown ? Color::Yellow : Color::Gray);

    if (hud.magicExpired) {
        hudLine(16, "마법 획득 불가 (시간 초과)", Color::Red);
    } else {
        std::snprintf(buf, sizeof(buf), "마법 획득까지 %02d:%02d",
                      hud.magicSeconds / 60, hud.magicSeconds % 60);
        hudLine(16, buf, Color::Yellow);
    }

    hudLine(kStatusY, hud.curseStatus, hud.curseActive ? Color::Red : Color::DarkSkyBlue);

    hudLine(19, "<- -> 이동  ^ 회전  v 내리기  Esc 포기", Color::DarkGray);
    hudLine(20, "Space 낙하  P 일시정지  P → R 다시하기", Color::DarkGray);
}

void PlayView::drawStatus(const std::string& message, Color color)
{
    hudLine(kStatusY, message, color);
    console_.flush();
}

void PlayView::animateLineClear(const std::vector<int>& rows)
{
    // 원본: 가득 찬 줄에 왼쪽부터 파란 □를 10ms 간격으로 찍고, 다시 왼쪽부터 지운다
    const Cell sweep{ kBlank, Color::White, Color::Blue };
    const Cell empty{ kBlank, Color::Gray, Color::Black };

    for (int row : rows) {
        for (const Cell& cell : { sweep, empty }) {
            for (int c = Board::kFirstCol; c <= Board::kLastCol; ++c) {
                putCell(kOriginX + c * 2, originY_ + row, cell);
                shown_[row][c] = cell;
                console_.flush();
                console_.sleepMs(10);
            }
        }
    }
}
