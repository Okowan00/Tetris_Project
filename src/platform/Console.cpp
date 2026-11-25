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

void Console::drawPixels(int x, int y, int width, int rows, const std::vector<Color>& pixels)
{
    for (int row = 0; row < rows; ++row) {
        moveTo(x, y + row);
        for (int col = 0; col < width; ++col) {
            const auto upper = static_cast<std::size_t>(row * 2 * width + col);
            writeHalfBlock(pixels[upper], pixels[upper + static_cast<std::size_t>(width)]);
        }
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
