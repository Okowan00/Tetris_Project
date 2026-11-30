#pragma once
#ifdef _WIN32
#include "platform/Console.h"

// Windows 콘솔 구현 (원본 코드와 같은 windows.h / conio.h 사용)
class WinConsole : public Console {
public:
    WinConsole();
    ~WinConsole() override;

    void moveTo(int x, int y) override;
    void setColor(Color fg, Color bg) override;
    void write(const std::string& text) override;
    void clear() override;
    int rows() const override;
    void writeHalfBlock(Color top, Color bottom) override;
    void drawPixels(int x, int y, int width, int rows, const std::vector<Color>& pixels) override;
    std::optional<Input> pollKey() override;

private:
    void* out_;   // HANDLE (헤더에 windows.h를 넣지 않으려고 void*로 보관)
    std::string pending_;  // 한글 글자 하나를 영문 키로 바꿨을 때 아직 넘겨주지 않은 키들
};

#endif
