#pragma once

#include <string>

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

// 한글 자판(두벌식)이 켜져 있을 때 들어온 한글을 같은 자리의 영문 키로 바꾼다.
// 예: 'ㅎ' → "g", 'ㅔ' → "p", 완성된 글자 '하' → "gk" (눌린 키 순서대로)
// 한글이 아니면 빈 문자열을 돌려준다.
inline std::string keysFromHangul(char32_t cp)
{
    // 호환 자모 ㄱ(U+3131) ~ ㅎ(U+314E)
    static const char* const kConsonants[30] = {
        "r", "r", "rt", "s", "sw", "sg", "e", "e", "f", "fr", "fa", "fq", "ft", "fx", "fv",
        "fg", "a", "q", "q", "qt", "t", "t", "d", "w", "w", "c", "z", "x", "v", "g" };
    // 모음 ㅏ(U+314F) ~ ㅣ(U+3163), 완성형 글자의 중성 순서와 같다
    static const char* const kVowels[21] = {
        "k", "o", "i", "o", "j", "p", "u", "p", "h", "hk", "ho", "hl", "y", "n", "nj",
        "np", "nl", "b", "m", "ml", "l" };
    // 완성형 글자의 초성 19개 / 종성 28개(0번은 받침 없음)
    static const char* const kInitials[19] = {
        "r", "r", "s", "e", "e", "f", "a", "q", "q", "t", "t", "d", "w", "w", "c", "z", "x", "v", "g" };
    static const char* const kFinals[28] = {
        "", "r", "r", "rt", "s", "sw", "sg", "e", "f", "fr", "fa", "fq", "ft", "fx", "fv",
        "fg", "a", "q", "qt", "t", "t", "d", "w", "c", "z", "x", "v", "g" };

    if (cp >= 0x3131 && cp <= 0x314E) return kConsonants[cp - 0x3131];
    if (cp >= 0x314F && cp <= 0x3163) return kVowels[cp - 0x314F];
    if (cp >= 0xAC00 && cp <= 0xD7A3) {
        const unsigned s = static_cast<unsigned>(cp - 0xAC00);
        return std::string(kInitials[s / 588]) + kVowels[(s % 588) / 28] + kFinals[s % 28];
    }
    return {};
}
