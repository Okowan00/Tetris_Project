// 마녀의 성 테트리스 (Witch's Castle Tetris)
// 객체지향프로그래밍 기말 팀 프로젝트 - 원본 C 콘솔 테트리스를 C++ 객체지향 구조로 재구성

#include <exception>
#include <iostream>
#include "app/Game.h"
#include "common/GameError.h"
#include "platform/Audio.h"
#include "platform/Console.h"

int main()
{
    try {
        auto audio = createAudio();
        auto console = createConsole();   // 콘솔을 쓸 수 없으면 ConsoleError
        Game game(*console, *audio);       // 방 데이터가 잘못되면 ConfigError
        game.run();
        // console이 먼저 소멸하며 화면·커서·터미널 설정을 원래대로 돌려놓는다 (RAII)
    } catch (const ConsoleError& e) {
        std::cerr << "[화면 오류] " << e.what() << '\n';
        return 2;
    } catch (const ConfigError& e) {
        std::cerr << "[데이터 오류] " << e.what() << '\n';
        return 3;
    } catch (const std::exception& e) {
        std::cerr << "[예상하지 못한 오류] " << e.what() << '\n';
        return 1;
    }
    return 0;
}
