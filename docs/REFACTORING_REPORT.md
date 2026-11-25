# WitchCastleTetris 리팩토링 보고서

## 1. 리팩토링 목적

저주 효과, 방 진행도, 블록 조작의 책임을 분명하게 한다. 기존 저주 10종의 설정과 실행 시점, 스토리, 입력 처리, 점수 공식, 방 목표, 난수 호출 순서를 유지한다.

## 2. 변경 전 문제점

- `Effect`가 `modify`와 `trigger`를 모두 노출했다. `Curse`는 모든 효과에 같은 함수를 호출하고, 해당 동작이 없는 효과는 기본 빈 구현에 의존했다.
- `RoomPlay`가 입력과 프레임 처리, 저주, 화면, 효과음을 조율하면서 점수와 지운 줄 수를 직접 갱신했다. 목표 달성 비교식도 루프의 두 위치에 있었다.
- `Playfield`는 이동, 회전, 낙하에서 각각 후보 충돌 여부를 확인하고 활성 블록에 대입했다.

## 3. 수정한 파일

| 경로 | 작업 |
| --- | --- |
| `src/curse/Effect.h` | 효과 인터페이스를 분리하고 구체 효과 10종의 기반 클래스를 지정했다. |
| `src/curse/Curse.h`, `src/curse/Curse.cpp` | 효과 보관 순서를 유지하고 실행 단계별로 해당 인터페이스를 호출하도록 했다. |
| `src/curse/CurseBook.cpp` | 등록하는 효과가 실행 인터페이스를 구현하는지 컴파일 시 확인한다. |
| `src/scene/RoomPlay.h`, `src/scene/RoomPlay.cpp` | 점수, 줄 수, 목표 판정과 HUD 데이터 조회를 `RoomProgress`에 위임했다. |
| `src/scene/RoomProgress.h`, `src/scene/RoomProgress.cpp` | 방 진행도 클래스를 추가했다. |
| `src/core/Playfield.h`, `src/core/Playfield.cpp` | 후보 충돌 검사와 적용을 `acceptCandidate`로 모았다. |
| `CMakeLists.txt` | 소스 자동 등록에 새 클래스가 포함되고, CTest 대상에도 구현을 명시했다. 표준을 C++17로 설정했다. |
| `WitchCastleTetris.vcxproj`, `WitchCastleTetris.vcxproj.filters` | 새 소스와 헤더를 등록하고 프로젝트의 Debug·Release C++ 표준을 C++17로 설정했다. |
| `tests/Regression.cpp` | 핵심 동작 회귀 테스트와 방 루프·HUD 통합 테스트를 추가했다. |
| `README.md` | Visual Studio 빌드 안내의 표준 버전을 C++17로 맞췄다. |
| `docs/REFACTORING_REPORT.md` | 설계 변경과 검증 결과를 기록했다. |

## 4. 변경 전후 핵심 코드

### 저주 효과

변경 전에는 공통 기반 클래스에서 기본 동작을 정의했다.

```cpp
virtual void modify(Rules& rules) const { (void)rules; }
virtual void trigger(Playfield& field) { (void)field; }
```

변경 후에는 `Effect`에 공통 상태 문구를 두고 두 실행 인터페이스에서 각각 순수 가상 함수를 선언한다. `Curse`는 기존 효과 목록을 순회하며 `fire`에서 `InstantEffect`를, `applyTo`에서 활성 상태일 때 `RuleEffect`를 호출한다. 아래는 `fire`의 효과 호출 부분이다.

```cpp
for (const auto& effect : effects_) {
    if (auto* instant = dynamic_cast<InstantEffect*>(effect.get())) {
        instant->trigger(field);
    }
}
```

### 방 진행도

변경 전에는 `RoomPlay::lockPiece`에서 점수와 줄 수를 직접 더하고 루프에서 `lines_ >= room_.targetLines`를 비교했다.

```cpp
score_ += cleared * (100 + (room_.number - 1) * 10);
lines_ += cleared;
```

변경 후에는 `RoomPlay`가 줄 삭제 직후 `progress_.recordClearedLines(...)`를 호출한다. `RoomProgress`는 방 번호로 줄당 점수를 계산하고 누적 점수 참조에 반영한다. 기존 두 판정 위치에서 `progress_.isCleared()`를 호출하고 HUD도 진행도 객체에서 값을 읽는다. 방 실패 시 누적 점수를 되돌리는 코드는 기존 `PlayScene`에 있다.

```cpp
void RoomProgress::recordClearedLines(int count)
{
    score_ += count * pointsPerLine_;
    lines_ += count;
}
```

### 블록 조작

변경 전에는 조작별로 `board_.collides`를 호출하고 성공 시 `piece_`를 대입했다. 변경 후에는 세 조작이 아래 함수를 호출한다. 회전 후보는 기존 순서 `{0, -1, 1, -2, 2}`로 검사한다.

```cpp
bool Playfield::acceptCandidate(const Tetromino& candidate)
{
    if (board_.collides(candidate)) return false;
    piece_ = candidate;
    return true;
}
```

## 5. 적용한 객체지향 원칙

- **단일 책임 원칙(SRP)**. `RoomProgress`는 점수와 목표 달성을 관리하고 `RoomPlay`는 입력, 루프, 화면, 효과음에 필요한 호출 순서를 조율한다.
- **인터페이스 분리 원칙(ISP)**. 지속 효과는 `modify`를, 순간 효과는 `trigger`를 구현한다.
- **캡슐화**. 진행도 갱신은 `recordClearedLines`를 거치며 블록 후보 적용은 `Playfield`의 비공개 함수에서 처리한다.
- **다형성**. `Curse`는 실행 단계에 맞는 효과 인터페이스에서 가상 함수를 호출하고, 상태 문구는 공통 `Effect` 인터페이스로 읽는다. `CurseBook`이 구체 효과와 발동 조건을 조합한다.

## 6. 변경 후 클래스 관계

```mermaid
classDiagram
    Effect <|-- RuleEffect
    Effect <|-- InstantEffect
    RuleEffect ..> Rules
    InstantEffect ..> Playfield
    Curse *-- Trigger
    Curse *-- Effect
    CurseBook ..> Curse
    PlayScene ..> RoomPlay
    RoomPlay *-- RoomProgress
    RoomPlay *-- PlayView
    RoomPlay *-- Curse
    RoomPlay *-- Playfield
    Playfield *-- Board
    Playfield *-- Tetromino
    Playfield *-- PieceGenerator
```

`RoomProgress`는 `GameContext`의 점수를 참조하고 방별 줄 수와 목표를 자체 보관한다.

## 7. 빌드 및 테스트 결과

| 환경 | 결과 |
| --- | --- |
| Windows · CMake/Ninja · GCC 15.2.0 · Release | C++17 게임 및 테스트 빌드 성공. CTest 1/1 통과. |
| Windows · Visual Studio 프로젝트 · MSBuild · Debug x64 | C++17 빌드 성공. 첫 시도의 `FileTracker` 접근 거부 오류(MSB4018)는 샌드박스 밖에서 재실행해 해결했다. |
| Windows · CMake Visual Studio 생성기 | 샌드박스에서 같은 `FileTracker` 권한 오류로 컴파일러 감지 실패. CMake 빌드와 테스트는 Ninja/GCC로 완료했다. |

CTest 실행 항목 하나에 다음 검증이 포함된다.

- 10개 방의 줄당 점수, 여러 줄 점수 합산, 누적 점수, 목표 도달 및 초과 판정
- 저주 10종의 발동 경계, 지속 시간, 재발동, 고정 횟수 조건, 순간 효과와 상시 규칙
- 블록 확률 분기와 고정 시드에서의 생성 순서
- 이동, 낙하, 회전, 좌우 후보가 모두 가능할 때 왼쪽 우선, 두 칸 Wall Kick, 모든 후보가 막혔을 때 위치 유지
- 블록 고정, 복수 줄 감지 및 삭제, 윗줄 이동
- `RoomPlay::run()`에 좌우 이동과 하드 드롭을 입력해 방 클리어 결과와 HUD의 `1 / 1`, 누적 점수 `350` 확인

```powershell
cmake -S . -B build/refactor-gcc -G Ninja -DCMAKE_CXX_COMPILER=g++ -DCMAKE_BUILD_TYPE=Release
cmake --build build/refactor-gcc --parallel 4
ctest --test-dir build/refactor-gcc --output-on-failure
```

실제 콘솔에서 10개 방을 끝까지 플레이하는 수동 검증, 오디오 재생, 120초 경과 후 실패 화면, macOS·Linux 실행은 수행하지 않았다.

## 8. 향후 개선 가능 사항

- 테스트에서 방 루프의 실패와 재도전까지 실행해 점수 복구와 시한 저주에 따른 장면 전환을 검증할 수 있다.
- **기존 동작과 안내의 불일치.** 7번 방의 저주 설명은 새 블록의 25%가 거인의 조각으로 나온다고 안내한다. 기존 `Playfield` 생성자는 현재 블록과 첫 NEXT를 `generator_.next(0)`으로 뽑아 첫 두 블록에는 이 확률을 적용하지 않는다. 기존 생성 순서를 보존했으며, 초기 두 블록에도 확률을 적용할지는 별도 규칙 변경으로 다룰 수 있다.
