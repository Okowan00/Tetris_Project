#ifdef _WIN32
#include "platform/WinConsole.h"
#include "common/GameError.h"
#include "platform/TextUtil.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <conio.h>

namespace {
// 원본의 #define EXT_KEY, KEY_LEFT ... 값
constexpr int kExtKey = 0xE0;     // 방향키를 누르면 먼저 들어오는 값
constexpr int kKeyLeft = 0x4b;
constexpr int kKeyRight = 0x4d;
constexpr int kKeyUp = 0x48;
constexpr int kKeyDown = 0x50;

// 캐릭터까지 보이는 창 크기
constexpr SHORT kWantedCols = 80;
constexpr SHORT kWantedRows = 36;

void setCursorVisible(HANDLE out, bool visible)
{
    CONSOLE_CURSOR_INFO info{};
    info.dwSize = 1;
    info.bVisible = visible ? TRUE : FALSE;
    SetConsoleCursorInfo(out, &info);
}

int visibleRows(HANDLE out)
{
    CONSOLE_SCREEN_BUFFER_INFO info{};
    if (!GetConsoleScreenBufferInfo(out, &info)) return 25;
    return info.srWindow.Bottom - info.srWindow.Top + 1;
}

// 창이 낮으면 늘려 본다. 안 되는 환경이면 그대로 두고, 화면 쪽에서 rows()를 보고 맞춘다.
void growWindow(HANDLE out)
{
    if (visibleRows(out) >= kWantedRows) return;

    // 새 터미널(Windows Terminal): 창 크기 변경 제어 문자
    DWORD mode = 0;
    if (GetConsoleMode(out, &mode) && SetConsoleMode(out, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING)) {
        const std::string request = "\x1b[8;" + std::to_string(kWantedRows) + ";"
                                  + std::to_string(kWantedCols) + "t";
        DWORD written = 0;
        WriteConsoleA(out, request.data(), static_cast<DWORD>(request.size()), &written, nullptr);
        Sleep(150);
        SetConsoleMode(out, mode);
    }
    if (visibleRows(out) >= kWantedRows) return;

    // 기존 콘솔 창(conhost)
    CONSOLE_SCREEN_BUFFER_INFO info{};
    if (!GetConsoleScreenBufferInfo(out, &info)) return;
    if (info.dwSize.Y < kWantedRows) {
        const COORD size{ info.dwSize.X, kWantedRows };
        SetConsoleScreenBufferSize(out, size);
    }
    SMALL_RECT window = info.srWindow;
    window.Top = 0;
    window.Bottom = kWantedRows - 1;
    SetConsoleWindowInfo(out, TRUE, &window);
}
} // namespace

WinConsole::WinConsole()
    : out_(GetStdHandle(STD_OUTPUT_HANDLE))
{
    CONSOLE_SCREEN_BUFFER_INFO info{};
    if (out_ == INVALID_HANDLE_VALUE || out_ == nullptr || !GetConsoleScreenBufferInfo(out_, &info)) {
        throw ConsoleError("콘솔 창을 찾을 수 없습니다. 명령 프롬프트나 Visual Studio에서 실행해 주세요.");
    }
    // /utf-8로 빌드한 경우에만 콘솔을 UTF-8로 전환 (기본 빌드는 CP949 그대로)
    if (text::kUtf8Literals) SetConsoleOutputCP(CP_UTF8);
    growWindow(out_);
    // 원본은 커서를 gotoxy(77,23)으로 치웠지만, 여기서는 커서를 아예 숨긴다
    setCursorVisible(out_, false);
}

WinConsole::~WinConsole()
{
    setColor(Color::Gray, Color::Black);
    setCursorVisible(out_, true);
}

void WinConsole::moveTo(int x, int y)
{
    COORD pos{ static_cast<SHORT>(x), static_cast<SHORT>(y) };
    SetConsoleCursorPosition(out_, pos);
}

void WinConsole::setColor(Color fg, Color bg)
{
    WORD attr = static_cast<WORD>(static_cast<int>(fg) | (static_cast<int>(bg) << 4));
    SetConsoleTextAttribute(out_, attr);
}

void WinConsole::write(const std::string& text)
{
    DWORD written = 0;
    WriteConsoleA(out_, text.data(), static_cast<DWORD>(text.size()), &written, nullptr);
}

void WinConsole::clear()
{
    CONSOLE_SCREEN_BUFFER_INFO info{};
    GetConsoleScreenBufferInfo(out_, &info);
    DWORD size = static_cast<DWORD>(info.dwSize.X) * info.dwSize.Y;
    COORD home{ 0, 0 };
    DWORD n = 0;
    FillConsoleOutputCharacterA(out_, ' ', size, home, &n);
    FillConsoleOutputAttribute(out_, static_cast<WORD>(Color::Gray), size, home, &n);
    SetConsoleCursorPosition(out_, home);
    setCursorVisible(out_, false);
}

int WinConsole::rows() const
{
    return visibleRows(out_);
}

void WinConsole::writeHalfBlock(Color top, Color bottom)
{
    // CP949에는 없는 글자라서 유니코드 함수로 쓴다
    const wchar_t upperHalf = 0x2580;
    DWORD written = 0;
    setColor(top, bottom);
    WriteConsoleW(out_, &upperHalf, 1, &written, nullptr);
}

void WinConsole::drawPixels(int x, int y, int width, int rows, const std::vector<Color>& pixels)
{
    // 한 칸씩 쓰면 그리는 도중의 모습이 보이므로 한 번에 내보낸다
    std::vector<CHAR_INFO> cells(static_cast<std::size_t>(width * rows));
    for (int row = 0; row < rows; ++row) {
        for (int col = 0; col < width; ++col) {
            const auto upper = static_cast<std::size_t>(row * 2 * width + col);
            const int top = static_cast<int>(pixels[upper]);
            const int bottom = static_cast<int>(pixels[upper + static_cast<std::size_t>(width)]);
            CHAR_INFO& cell = cells[static_cast<std::size_t>(row * width + col)];
            cell.Char.UnicodeChar = 0x2580;
            cell.Attributes = static_cast<WORD>(top | (bottom << 4));
        }
    }
    const COORD size{ static_cast<SHORT>(width), static_cast<SHORT>(rows) };
    const COORD origin{ 0, 0 };
    SMALL_RECT area{ static_cast<SHORT>(x), static_cast<SHORT>(y),
                     static_cast<SHORT>(x + width - 1), static_cast<SHORT>(y + rows - 1) };
    WriteConsoleOutputW(out_, cells.data(), size, origin, &area);
}

std::optional<Input> WinConsole::pollKey()
{
    if (!pending_.empty()) {
        const char next = pending_.front();
        pending_.erase(0, 1);
        return inputFromChar(next);
    }

    if (!_kbhit()) return std::nullopt;

    // 원본은 _getche()를 썼지만 입력 글자가 화면에 찍히지 않도록 _getch() 계열 사용.
    // 한글 자판으로 입력한 글자도 받을 수 있도록 유니코드로 읽는 _getwch()를 쓴다.
    int c = _getwch();
    if (c == kExtKey || c == 0) {
        switch (_getwch()) {
        case kKeyLeft:   return Input{ Key::Left, 0 };
        case kKeyRight:  return Input{ Key::Right, 0 };
        case kKeyUp:     return Input{ Key::Up, 0 };
        case kKeyDown:   return Input{ Key::Down, 0 };
        default:        return Input{ Key::Other, 0 };
        }
    }
    if (c >= 0x80) {
        // 한글 자판일 때 'ㅎ', '하' 같은 글자를 같은 자리의 영문 키로 바꾼다
        pending_ = keysFromHangul(static_cast<char32_t>(c));
        if (pending_.empty()) return Input{ Key::Other, 0 };
        return pollKey();
    }
    return inputFromChar(c);
}

#endif
