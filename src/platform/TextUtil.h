#pragma once
#include <string>
#include <vector>

// 한글 문자열의 화면 폭 계산.
// Visual Studio에서 /utf-8 없이 빌드하면 문자열 리터럴이 CP949(한글 2바이트)로,
// g++/clang++이나 /utf-8로 빌드하면 UTF-8(한글 3바이트)로 저장된다.
// 어느 쪽이든 동작하도록 컴파일 시점에 판별한다.
namespace text {

inline constexpr bool kUtf8Literals = (sizeof("가") == 4);

struct CharInfo {
    int bytes;   // 이 글자가 차지하는 바이트 수
    int width;   // 화면에서 차지하는 칸 수 (한글 2, 영문 1)
};

CharInfo charAt(const std::string& s, std::size_t i);
int displayWidth(const std::string& s);

// width 칸에 맞춰 자르거나 공백으로 채움 (이전 글자 지우기용)
std::string fit(const std::string& s, int width);

// width 칸을 넘지 않게 단어 단위로 줄바꿈
std::vector<std::string> wrap(const std::string& s, int width);

} // namespace text
