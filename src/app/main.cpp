// 마녀의 성 테트리스 (Witch's Castle Tetris)
// 객체지향프로그래밍 기말 팀 프로젝트 - 원본 C 콘솔 테트리스를 C++ 객체지향 구조로 재구성

#include <exception>
#include <iostream>
#include <string>
#include "app/Game.h"
#include "common/GameError.h"
#include "platform/Audio.h"
#include "platform/Console.h"

int main(int argc, char* argv[])
{
    const bool attackDemo = argc >= 2 && std::string(argv[1]) == "--attack";
    if (attackDemo) {
        const std::string powers = argc >= 3 ? argv[2] : "";
        if (powers.size() != 9 || powers.find_first_not_of("01") != std::string::npos) {
            std::cerr << "[입력 오류] --attack 뒤에 0과 1로 된 9자리를 주세요. 예: --attack 101100000\n";
            return 4;
        }
    }

    // WitchCastleTetris.exe --mute  → 소리 없이 실행 (다른 옵션 뒤에 붙여도 된다)
    bool mute = false;
    for (int i = 1; i < argc; ++i) mute = mute || std::string(argv[i]) == "--mute";

    try {
        std::unique_ptr<Audio> audio = mute ? std::make_unique<SilentAudio>() : createAudio();
        auto console = createConsole();   // 콘솔을 쓸 수 없으면 ConsoleError
        Game game(*console, *audio);       // 방 데이터가 잘못되면 ConfigError
        // WitchCastleTetris.exe --attack 101100000  → 마지막 연출만 바로 본다
        if (attackDemo) game.runAttackDemo(argv[2]);
        else game.run();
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
