#pragma once
#include <memory>
#include <optional>
#include <string>
#include <vector>
#include "common/Color.h"
#include "platform/Input.h"

// 원본의 gotoxy / SetColor / _kbhit / _getch / Sleep 을 묶은 추상 클래스.
// Windows(WinConsole)와 Mac·Linux(PosixConsole)가 각각 구현한다.
// 게임 코드는 이 인터페이스만 알기 때문에 windows.h에 묶이지 않는다.
class Console {
public:
    Console() = default;
    Console(const Console&) = delete;              // 다형성 부모: 값 복사·대입으로 인한 슬라이싱 방지
    Console& operator=(const Console&) = delete;
    virtual ~Console() = default;

    virtual void moveTo(int x, int y) = 0;                                // gotoxy
    virtual void setColor(Color fg, Color bg = Color::Black) = 0;         // SetColor
    virtual void write(const std::string& text) = 0;                     // printf
    virtual void clear() = 0;                                            // system("cls")
    virtual int rows() const { return 25; }                              // 창에 보이는 줄 수
    // 글자 한 칸의 위쪽 절반과 아래쪽 절반을 다른 색으로 칠한다 (지원하지 않으면 그리지 않음)
    virtual void writeHalfBlock(Color, Color) {}
    // 픽셀 그림을 한 번에 그린다. pixels는 가로 width, 세로 rows * 2개의 색
    virtual void drawPixels(int x, int y, int width, int rows, const std::vector<Color>& pixels);
    virtual void flush() {}                                              // 버퍼를 화면에 반영
    virtual std::optional<Input> pollKey() = 0;                          // _kbhit + _getch

    void print(int x, int y, const std::string& text,
               Color fg = Color::Gray, Color bg = Color::Black);
    Input waitKey();          // 키가 눌릴 때까지 대기
    void drainKeys();         // 쌓여 있는 키 입력 버리기
    void sleepMs(int ms);     // Sleep
};

// 현재 플랫폼에 맞는 Console 생성
std::unique_ptr<Console> createConsole();
