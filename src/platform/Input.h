#pragma once

// 플랫폼과 상관없이 게임이 다루는 입력
enum class Key { Left, Right, Up, Down, Space, Enter, Escape, Char, Other };

// 키 하나의 입력 (Console 구현이 플랫폼별 키 코드를 이 형태로 바꿔 준다)
struct Input {
    Key key = Key::Other;
    char ch = 0;   // key == Key::Char 일 때 소문자 문자
};

// 일반 문자 코드를 Input으로 변환 (방향키 같은 확장키는 각 Console 구현이 처리)
inline Input inputFromChar(int c)
{
    if (c == ' ') return { Key::Space, ' ' };
    if (c == '\r' || c == '\n') return { Key::Enter, 0 };
    if (c == 27) return { Key::Escape, 0 };
    if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
    if (c > ' ' && c < 127) return { Key::Char, static_cast<char>(c) };
    return { Key::Other, 0 };
}
