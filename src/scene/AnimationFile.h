#pragma once
#include <filesystem>
#include "scene/Animation.h"

// 그림 txt 파일을 읽어 Animation을 만든다. 형식은 assets/sprites의 파일 머리말에 적혀 있다.
// 잘못된 파일이면 파일 이름과 줄 번호를 담아 ConfigError.
Animation loadAnimation(const std::filesystem::path& path);
