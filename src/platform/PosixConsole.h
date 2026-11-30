#pragma once
#ifndef _WIN32
#include "platform/Console.h"

// Mac / Linux 터미널 구현 (ANSI 이스케이프 코드 + termios)
// 팀원이 MacBook에서도 테스트할 수 있도록 추가한 구현
class PosixConsole : public Console {
public:
    PosixConsole();
    ~PosixConsole() override;

    void moveTo(int x, int y) override;
    void setColor(Color fg, Color bg) override;
    void write(const std::string& text) override;
    void clear() override;
    int rows() const override;
    void writeHalfBlock(Color top, Color bottom) override;
    void flush() override;
    std::optional<Input> pollKey() override;

private:
    std::string buffer_;   // 한 프레임 출력을 모아 두었다가 flush에서 한 번에 출력
    std::string pending_;  // 한글 글자 하나를 영문 키로 바꿨을 때 아직 넘겨주지 않은 키들
};

#endif
