# 그래픽·연출 병합 보고서

## 1. 목적

`jaeSeop`의 캐릭터 그림, 방 입장 연출, 저주 테두리 깜빡임을 리팩토링된 `main`과 합친다. `REFACTORING_REPORT.md`에서 정한 책임 분리를 유지하고, 게임 규칙과 화면 동작은 바꾸지 않는다.

## 2. 병합 과정의 문제

- 텍스트 충돌은 없었지만 `PlayView`가 새 그림 클래스를 사용하면서 회귀 테스트 대상의 링크가 실패했다.
- `RoomPlay::borderColor`가 깜빡임 시간과 색을 직접 계산해, 호출 순서를 조율하는 `RoomPlay`의 책임과 맞지 않았다.

## 3. 수정한 파일

| 경로 | 작업 |
| --- | --- |
| `CMakeLists.txt` | 회귀 테스트 대상에 그림 관련 소스와 `CurseBorder`를 추가했다. |
| `src/scene/CurseBorder.h`, `src/scene/CurseBorder.cpp` | 저주 상태에 따른 테두리 색 계산 클래스를 추가했다. |
| `src/scene/RoomPlay.h`, `src/scene/RoomPlay.cpp` | 테두리 색 계산을 `CurseBorder`에 위임했다. |
| `WitchCastleTetris.vcxproj`, `WitchCastleTetris.vcxproj.filters` | 새 클래스를 등록했다. |
| `tests/Regression.cpp` | 테두리와 애니메이션 테스트를 추가했다. |

## 4. 변경 전후 핵심 코드

변경 전에는 `RoomPlay`가 깜빡임을 직접 계산했다.

```cpp
const bool lit = std::fmod(elapsed_, kBorderBlinkSeconds * 2.0) < kBorderBlinkSeconds;
```

변경 후에는 저주와 경과 시간을 넘기고 색을 받는다.

```cpp
const Color border = border_.colorAt(*curse_, elapsed_);
```

## 5. 적용한 객체지향 원칙

- **단일 책임 원칙(SRP)**. `CurseBorder`는 테두리 색을 정하고, `RoomPlay`는 그 값을 화면에 전달한다.
- **캡슐화**. 깜빡임 간격과 평소 색은 `CurseBorder.cpp` 안에만 있다.

## 6. 변경 후 클래스 관계

```mermaid
classDiagram
    RoomPlay *-- RoomProgress
    RoomPlay *-- CurseBorder
    RoomPlay *-- PlayView
    RoomPlay *-- Curse
    CurseBorder ..> Curse
    PlayView *-- SpriteView
    SpriteView ..> Animation
    Animation *-- Sprite
```

## 7. 빌드 및 테스트 결과

| 환경 | 결과 |
| --- | --- |
| macOS · clang++ · C++17 · `-Wall -Wextra -Wpedantic` | 게임 및 회귀 테스트 빌드 성공, 테스트 통과. |
| macOS · UBSan | 회귀 테스트 통과. |
| macOS · ASan | 테스트 시작 전 ASan 런타임 초기화에서 멈춰 검증하지 못했다. |

추가한 검증은 다음과 같다.

- 테두리: 발동 전후 회색, 발동 중 깜빡임, 상시 저주의 고정 테마색
- 애니메이션: 그림 순서와 반복, 잘못된 구성의 `ConfigError`

CMake 실행, Visual Studio 빌드, 실제 콘솔 플레이는 수행하지 않았다.

## 8. 향후 개선 가능 사항

- `PlayView`가 `characters::witch()`와 `characters::prince()`를 직접 호출하므로 회귀 테스트에도 `assets` 폴더가 필요하다. 그림을 생성자로 전달하면 파일 없이 테스트할 수 있다.
