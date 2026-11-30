#pragma once
#include <filesystem>

// assets 폴더 안의 파일 경로를 찾는다. 예: resourcePath("sprites/prince.txt")
// 실행 파일이 있는 폴더부터 위로 올라가며 찾고, 없으면 현재 폴더에서도 찾는다.
// 어디에도 없으면 ConfigError.
std::filesystem::path resourcePath(const std::filesystem::path& name);
