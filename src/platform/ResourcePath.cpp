#include "platform/ResourcePath.h"
#include <optional>
#include <system_error>
#include "common/GameError.h"

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace fs = std::filesystem;

namespace {
constexpr int kMaxParents = 4;   // x64/Debug 안에서 실행해도 프로젝트 폴더까지 올라간다

fs::path executableDirectory()
{
#ifdef _WIN32
    wchar_t buffer[1024]{};
    const DWORD length = GetModuleFileNameW(nullptr, buffer, 1024);
    if (length == 0 || length >= 1024) return {};
    return fs::path(buffer).parent_path();
#else
    std::error_code error;
    const fs::path exe = fs::read_symlink("/proc/self/exe", error);   // Mac에는 없으므로 현재 폴더에서 찾게 된다
    return error ? fs::path{} : exe.parent_path();
#endif
}

std::optional<fs::path> findUpward(fs::path directory, const fs::path& name)
{
    for (int i = 0; i <= kMaxParents && !directory.empty(); ++i) {
        const fs::path candidate = directory / "assets" / name;
        std::error_code error;
        if (fs::is_regular_file(candidate, error)) return candidate;
        if (directory == directory.parent_path()) break;
        directory = directory.parent_path();
    }
    return std::nullopt;
}
} // namespace

fs::path resourcePath(const fs::path& name)
{
    if (auto found = findUpward(executableDirectory(), name)) return *found;

    std::error_code error;
    if (auto found = findUpward(fs::current_path(error), name)) return *found;
    throw ConfigError("파일을 찾을 수 없습니다: assets/" + name.generic_string());
}
