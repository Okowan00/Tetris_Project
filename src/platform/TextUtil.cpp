#include "platform/TextUtil.h"

namespace text {

namespace {

bool isWide(unsigned cp)
{
    return (cp >= 0x1100 && cp <= 0x115F)    // 한글 자모
        || (cp >= 0x2E80 && cp <= 0xA4CF)    // CJK, 한글 호환 자모
        || (cp >= 0xAC00 && cp <= 0xD7A3)    // 한글 음절
        || (cp >= 0xF900 && cp <= 0xFAFF)
        || (cp >= 0xFF00 && cp <= 0xFF60)
        || (cp >= 0xFFE0 && cp <= 0xFFE6);
}

} // namespace

CharInfo charAt(const std::string& s, std::size_t i)
{
    const unsigned char c = static_cast<unsigned char>(s[i]);
    if (c < 0x80) return { 1, 1 };

    if (!kUtf8Literals) {
        // CP949: 0x80 이상이면 2바이트 한글, 콘솔에서 2칸
        return { (i + 1 < s.size()) ? 2 : 1, 2 };
    }

    int len = 1;
    unsigned cp = c;
    if ((c & 0xE0) == 0xC0) { len = 2; cp = c & 0x1F; }
    else if ((c & 0xF0) == 0xE0) { len = 3; cp = c & 0x0F; }
    else if ((c & 0xF8) == 0xF0) { len = 4; cp = c & 0x07; }
    if (i + len > s.size()) return { 1, 1 };
    for (int k = 1; k < len; ++k) {
        cp = (cp << 6) | (static_cast<unsigned char>(s[i + k]) & 0x3F);
    }
    return { len, isWide(cp) ? 2 : 1 };
}

int displayWidth(const std::string& s)
{
    int w = 0;
    for (std::size_t i = 0; i < s.size();) {
        CharInfo ci = charAt(s, i);
        w += ci.width;
        i += ci.bytes;
    }
    return w;
}

std::string fit(const std::string& s, int width)
{
    std::string out;
    int w = 0;
    for (std::size_t i = 0; i < s.size();) {
        CharInfo ci = charAt(s, i);
        if (w + ci.width > width) break;
        out.append(s, i, ci.bytes);
        w += ci.width;
        i += ci.bytes;
    }
    out.append(static_cast<std::size_t>(width - w), ' ');
    return out;
}

std::vector<std::string> wrap(const std::string& s, int width)
{
    std::vector<std::string> lines;
    std::string cur;
    int curW = 0;

    std::size_t start = 0;
    while (start <= s.size()) {
        std::size_t end = s.find(' ', start);
        if (end == std::string::npos) end = s.size();
        std::string word = s.substr(start, end - start);
        int w = displayWidth(word);

        if (cur.empty()) {
            cur = word;
            curW = w;
        } else if (curW + 1 + w <= width) {
            cur += ' ';
            cur += word;
            curW += 1 + w;
        } else {
            lines.push_back(cur);
            cur = word;
            curW = w;
        }
        start = end + 1;
    }
    if (!cur.empty()) lines.push_back(cur);
    return lines;
}

} // namespace text
