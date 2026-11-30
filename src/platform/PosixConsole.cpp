#ifndef _WIN32
#include "platform/PosixConsole.h"
#include "common/GameError.h"

#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <sys/ioctl.h>
#include <termios.h>
#include <unistd.h>

namespace {

// Ctrl+C로 강제 종료될 때도 터미널 설정을 되돌리려면 시그널 핸들러가 접근할 수 있어야 해서
// 이 파일 안에서만 보이는 변수로 둔다 (Windows 빌드에는 포함되지 않음).
termios g_original{};
bool g_saved = false;

void restoreTerminal()
{
    if (!g_saved) return;
    tcsetattr(STDIN_FILENO, TCSANOW, &g_original);
    const char reset[] = "\x1b[0m\x1b[?25h\n";
    ssize_t r = ::write(STDOUT_FILENO, reset, sizeof(reset) - 1);
    (void)r;
    g_saved = false;
}

void onSignal(int sig)
{
    restoreTerminal();
    std::_Exit(128 + sig);
}

// Windows 색 번호(비트: 1=파랑, 2=초록, 4=빨강, 8=밝게) → ANSI 색 번호(1=빨강, 2=초록, 4=파랑)
int toAnsi(Color c)
{
    int v = static_cast<int>(c);
    int ansi = ((v & 4) ? 1 : 0) | ((v & 2) ? 2 : 0) | ((v & 1) ? 4 : 0);
    return ansi;
}

bool isBright(Color c) { return (static_cast<int>(c) & 8) != 0; }

bool readByte(unsigned char& c)
{
    return ::read(STDIN_FILENO, &c, 1) == 1;
}

} // namespace

PosixConsole::PosixConsole()
{
    if (!isatty(STDIN_FILENO) || !isatty(STDOUT_FILENO)) {
        throw ConsoleError("터미널에서 실행해 주세요. (입출력이 터미널이 아닙니다)");
    }
    if (tcgetattr(STDIN_FILENO, &g_original) == 0) {
        g_saved = true;
        termios raw = g_original;
        raw.c_lflag &= ~static_cast<tcflag_t>(ICANON | ECHO);
        raw.c_cc[VMIN] = 0;    // 키가 없으면 바로 반환 (_kbhit 역할)
        raw.c_cc[VTIME] = 0;
        tcsetattr(STDIN_FILENO, TCSANOW, &raw);
        std::signal(SIGINT, onSignal);
        std::signal(SIGTERM, onSignal);
    }
    buffer_ += "\x1b[?25l";   // 커서 숨김
    flush();
}

PosixConsole::~PosixConsole()
{
    buffer_ += "\x1b[0m\x1b[2J\x1b[H";
    flush();
    restoreTerminal();
}

void PosixConsole::moveTo(int x, int y)
{
    char seq[32];
    std::snprintf(seq, sizeof(seq), "\x1b[%d;%dH", y + 1, x + 1);
    buffer_ += seq;
}

void PosixConsole::setColor(Color fg, Color bg)
{
    char seq[32];
    int f = (isBright(fg) ? 90 : 30) + toAnsi(fg);
    if (bg == Color::Black) {
        std::snprintf(seq, sizeof(seq), "\x1b[0;%d;49m", f);   // 49 = 터미널 기본 배경
    } else {
        int b = (isBright(bg) ? 100 : 40) + toAnsi(bg);
        std::snprintf(seq, sizeof(seq), "\x1b[0;%d;%dm", f, b);
    }
    buffer_ += seq;
}

void PosixConsole::write(const std::string& text)
{
    buffer_ += text;
}

void PosixConsole::clear()
{
    buffer_ += "\x1b[0m\x1b[2J\x1b[H\x1b[?25l";
    flush();
}

int PosixConsole::rows() const
{
    winsize size{};
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &size) != 0 || size.ws_row == 0) return 25;
    return size.ws_row;
}

void PosixConsole::writeHalfBlock(Color top, Color bottom)
{
    setColor(top, bottom);
    write("\xE2\x96\x80");   // U+2580 위쪽 절반 블록
}

void PosixConsole::flush()
{
    std::size_t done = 0;
    while (done < buffer_.size()) {
        ssize_t n = ::write(STDOUT_FILENO, buffer_.data() + done, buffer_.size() - done);
        if (n <= 0) break;
        done += static_cast<std::size_t>(n);
    }
    buffer_.clear();
}

std::optional<Input> PosixConsole::pollKey()
{
    if (!pending_.empty()) {
        const char next = pending_.front();
        pending_.erase(0, 1);
        return inputFromChar(next);
    }

    unsigned char c;
    if (!readByte(c)) return std::nullopt;

    if (c >= 0xC0) {
        // UTF-8 여러 바이트 글자 (한글 자판일 때 'ㅎ', '하' 등)
        const int extra = (c >= 0xF0) ? 3 : (c >= 0xE0) ? 2 : 1;
        char32_t cp = c & (0x3F >> extra);
        for (int i = 0; i < extra; ++i) {
            unsigned char cont;
            if (!readByte(cont) || (cont & 0xC0) != 0x80) return Input{ Key::Other, 0 };
            cp = (cp << 6) | (cont & 0x3F);
        }
        pending_ = keysFromHangul(cp);
        if (pending_.empty()) return Input{ Key::Other, 0 };
        return pollKey();
    }

    if (c == 27) {
        // 방향키는 ESC [ A 처럼 3바이트로 들어온다
        unsigned char c2, c3;
        if (!readByte(c2)) return Input{ Key::Escape, 0 };
        if ((c2 == '[' || c2 == 'O') && readByte(c3)) {
            switch (c3) {
            case 'A': return Input{ Key::Up, 0 };
            case 'B': return Input{ Key::Down, 0 };
            case 'C': return Input{ Key::Right, 0 };
            case 'D': return Input{ Key::Left, 0 };
            default:  return Input{ Key::Other, 0 };
            }
        }
        return Input{ Key::Other, 0 };
    }
    if (c == 127 || c == 8) return Input{ Key::Other, 0 };
    return inputFromChar(c);
}

#endif
