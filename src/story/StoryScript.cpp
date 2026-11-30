#include "story/StoryScript.h"
#include "platform/ResourcePath.h"

#include <fstream>
#include <sstream>
#include <string>
#include <vector>

namespace
{
    // TXT 파일에서 [Color] 형식의 색상 태그를 읽는다.
    Color parseColor(const std::string& name)
    {
        if (name == "Gray")       return Color::Gray;
        if (name == "White")      return Color::White;
        if (name == "Red")        return Color::Red;
        if (name == "Violet")     return Color::Violet;
        if (name == "SkyBlue")    return Color::SkyBlue;
        if (name == "Yellow")     return Color::Yellow;
        if (name == "DarkGray")   return Color::DarkGray;
        if (name == "DarkViolet") return Color::DarkViolet;

        return Color::Gray;
    }

    // TXT 파일을 읽어서 StoryLine 목록으로 변환한다.
    std::vector<StoryLine> loadStoryFile(const std::string& filename)
    {
        std::vector<StoryLine> lines;
        std::ifstream file(resourcePath("story/" + filename));

        if (!file.is_open())
        {
            lines.push_back({
                "[Story file not found: " + filename + "]",
                Color::Red
                });
            return lines;
        }

        std::string line;
        Color color = Color::Gray;

        while (std::getline(file, line))
        {
            // 파일 맨 앞의 BOM(보이지 않는 문자) 제거
            if (line.rfind("\xEF\xBB\xBF", 0) == 0) line.erase(0, 3);

            // Windows 줄바꿈(\r) 제거
            if (!line.empty() && line.back() == '\r') line.pop_back();

            // 색 태그 처리
            size_t endTag = line.find(']');
            if (!line.empty() && line[0] == '[' && endTag != std::string::npos)
            {
                color = parseColor(line.substr(1, endTag - 1));
                line = line.substr(endTag + 1);

                // 태그 뒤 공백 하나 제거
                if (!line.empty() && line[0] == ' ') line.erase(0, 1);
            }

            lines.push_back({ line, color });
        }

        return lines;
    }

    // 문자열 안의 특정 텍스트를 다른 텍스트로 교체한다.
    void replaceText(
        std::string& text,
        const std::string& from,
        const std::string& to)
    {
        if (from.empty())
            return;

        std::size_t pos = 0;

        while ((pos = text.find(from, pos)) != std::string::npos)
        {
            text.replace(pos, from.length(), to);
            pos += to.length();
        }
    }

    // StoryLine 목록의 텍스트를 일괄 교체한다.
    void replaceInLines(
        std::vector<StoryLine>& lines,
        const std::string& from,
        const std::string& to)
    {
        for (auto& line : lines)
        {
            replaceText(line.text, from, to);
        }
    }
}


// ============================================================
// 1. PROLOGUE
// ============================================================

std::vector<StoryLine> StoryScript::prologue() const
{
    return loadStoryFile("prologue.txt");
}


// ============================================================
// 2. CHAPTER TITLE
// ============================================================

std::string StoryScript::chapterTitle(Chapter chapter) const
{
    switch (chapter)
    {
    case Chapter::Rising:
        return "제1장  성의 아래층";

    case Chapter::Crisis:
        return "제2장  무너지는 성";

    case Chapter::Finale:
        return "최종장  마녀의 방";
    }

    return "";
}


// ============================================================
// 3. CHAPTER OPENING
// ============================================================

std::vector<StoryLine> StoryScript::chapterOpening(Chapter chapter) const
{
    switch (chapter)
    {
    case Chapter::Rising:
        return loadStoryFile("chapter_rising.txt");

    case Chapter::Crisis:
        return loadStoryFile("chapter_crisis.txt");

    case Chapter::Finale:
        return loadStoryFile("chapter_finale.txt");
    }

    return {};
}


// ============================================================
// 4. ROOM OPENING
// ============================================================

std::vector<StoryLine> StoryScript::roomOpening(const RoomData& room) const
{
    std::string filename =
        "room" + std::to_string(room.number) + ".txt";

    return loadStoryFile(filename);
}


// ============================================================
// 5. ROOM CLEARED
// ============================================================

std::vector<StoryLine> StoryScript::roomCleared(
    const RoomData& room,
    const std::optional<std::string>& nextRoomTitle) const
{
    if (!nextRoomTitle) return loadStoryFile("room_cleared_last.txt");
    auto lines = loadStoryFile("room_cleared.txt");

    replaceInLines(lines, "{ROOM_TITLE}", room.title);

    if (nextRoomTitle)
    {
        replaceInLines(
            lines,
            "{NEXT_ROOM_TITLE}",
            *nextRoomTitle
        );
    }
    else
    {
        replaceInLines(
            lines,
            "{NEXT_ROOM_TITLE}",
            "마지막 방"
        );
    }

    return lines;
}


// ============================================================
// 6. ROOM FAILED
// ============================================================

std::vector<StoryLine> StoryScript::roomFailed(
    const RoomData& room,
    const std::string& reason) const
{
    auto lines = loadStoryFile("room_failed.txt");

    replaceInLines(lines, "{ROOM_TITLE}", room.title);
    replaceInLines(lines, "{REASON}", reason);

    return lines;
}


// ============================================================
// 7. ENDING
// ============================================================

std::vector<StoryLine> StoryScript::ending(int score) const
{
    auto lines = loadStoryFile("ending.txt");

    replaceInLines(
        lines,
        "{SCORE}",
        std::to_string(score)
    );

    return lines;
}
