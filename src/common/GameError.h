#pragma once
#include <stdexcept>
#include <string>

// 게임에서 쓰는 예외 계층.
// main()에서 GameError 하나로 받아 사용자에게 원인을 보여 주고 종료한다.
class GameError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

// 콘솔(화면·키보드)을 쓸 수 없을 때. 예: 콘솔 창이 아닌 곳에서 실행
class ConsoleError : public GameError {
public:
    using GameError::GameError;
};

// 방·저주 같은 게임 데이터가 잘못 설정되었을 때. 예: 목표 줄이 0 이하
class ConfigError : public GameError {
public:
    using GameError::GameError;
};
