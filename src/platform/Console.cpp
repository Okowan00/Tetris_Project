#include "platform/Console.h"
#include <chrono>
#include <thread>

#ifdef _WIN32
#include "platform/WinConsole.h"
#else
#include "platform/PosixConsole.h"
#endif

void Console::print(int x, int y, const std::string& text, Color fg, Color bg)
{
    moveTo(x, y);
    setColor(fg, bg);
    write(text);
}

Input Console::waitKey()
{
    flush();
    while (true) {
        if (auto in = pollKey()) return *in;
        sleepMs(10);
    }
}

void Console::drainKeys()
{
    while (pollKey()) {}
}

void Console::sleepMs(int ms)
{
    std::this_thread::sleep_for(std::chrono::milliseconds(ms));
}

std::unique_ptr<Console> createConsole()
{
#ifdef _WIN32
    return std::make_unique<WinConsole>();
#else
    return std::make_unique<PosixConsole>();
#endif
}
