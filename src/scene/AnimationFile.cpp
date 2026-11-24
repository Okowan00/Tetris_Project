#include "scene/AnimationFile.h"
#include <algorithm>
#include <fstream>
#include <sstream>
#include <string>
#include <utility>
#include <vector>
#include "common/GameError.h"

namespace {

struct FrameText {
    std::string name;
    std::vector<std::string> pixels;
};

class AnimationReader {
public:
    explicit AnimationReader(const std::filesystem::path& path)
        : fileName_(path.filename().string()), in_(path)
    {
        if (!in_) throw ConfigError(fileName_ + ": 파일을 열 수 없습니다.");
    }

    Animation read()
    {
        std::string line;
        while (std::getline(in_, line)) {
            ++lineNumber_;
            if (lineNumber_ == 1 && line.rfind("\xEF\xBB\xBF", 0) == 0) line.erase(0, 3);   // UTF-8 BOM
            while (!line.empty() && (line.back() == '\r' || line.back() == ' ' || line.back() == '\t')) line.pop_back();
            if (line.empty() || line.front() == '#') continue;
            readLine(line);
        }
        return build();
    }

private:
    std::string fileName_;
    std::ifstream in_;
    int lineNumber_ = 0;
    double interval_ = 0.0;
    std::vector<std::string> order_;
    std::vector<FrameText> frames_;

    [[noreturn]] void fail(const std::string& reason) const
    {
        throw ConfigError(fileName_ + " " + std::to_string(lineNumber_) + "번째 줄: " + reason);
    }

    void readLine(const std::string& line)
    {
        std::istringstream words(line);
        std::string keyword;
        words >> keyword;
        if (keyword == "interval") {
            if (!(words >> interval_) || interval_ <= 0.0) fail("interval은 0보다 큰 수여야 합니다.");
        } else if (keyword == "order") {
            for (std::string name; words >> name;) order_.push_back(name);
        } else if (keyword == "frame") {
            std::string name;
            if (!(words >> name)) fail("frame 이름이 없습니다.");
            if (indexOf(name) >= 0) fail("frame 이름이 겹칩니다: " + name);
            frames_.push_back({ name, {} });
        } else {
            readPixels(line);
        }
    }

    void readPixels(const std::string& line)
    {
        if (frames_.empty()) fail("frame 줄보다 그림이 먼저 나왔습니다.");
        const auto& first = frames_.front().pixels;
        if (!first.empty() && line.size() != first.front().size()) {
            fail("가로가 " + std::to_string(first.front().size()) + "칸이어야 하는데 "
                 + std::to_string(line.size()) + "칸입니다.");
        }
        for (char c : line) {
            if (!Sprite::isPixel(c)) fail("쓸 수 없는 글자가 있습니다. ( . 0~9 a~f 만 가능 )");
        }
        frames_.back().pixels.push_back(line);
    }

    int indexOf(const std::string& name) const
    {
        const auto it = std::find_if(frames_.begin(), frames_.end(),
                                     [&name](const FrameText& frame) { return frame.name == name; });
        return it == frames_.end() ? -1 : static_cast<int>(it - frames_.begin());
    }

    Animation build() const
    {
        std::vector<int> order;
        for (const std::string& name : order_) {
            const int index = indexOf(name);
            if (index < 0) throw ConfigError(fileName_ + ": order에 없는 frame 이름이 있습니다: " + name);
            order.push_back(index);
        }
        try {
            std::vector<Animation::Frame> frames;
            for (const FrameText& frame : frames_) frames.push_back({ frame.name, Sprite(frame.pixels) });
            return Animation(std::move(frames), std::move(order), interval_);
        } catch (const ConfigError& e) {
            throw ConfigError(fileName_ + ": " + e.what());
        }
    }
};

} // namespace

Animation loadAnimation(const std::filesystem::path& path)
{
    return AnimationReader(path).read();
}
