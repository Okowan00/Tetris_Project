#pragma once
#include <string>
#include "common/Color.h"
#include "platform/Console.h"

// 화면 가로 가운데에 색 띠를 깔고 글자를 띄워 쓰는 연출용 제목 (방 입장, 게임오버)
namespace banner {
constexpr int kRows = 3;

std::string spaced(const std::string& s);   // "얼음의 방" → "얼 음 의  방"
std::string roomTitle(int number, const std::string& title);   // "제 1 방     얼 음 의  방"
void draw(Console& console, int y, const std::string& text, Color background);   // y부터 kRows줄
} // namespace banner
