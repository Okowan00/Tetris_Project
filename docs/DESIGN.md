# 마녀의 성 테트리스 설계 문서 (김재섭 초안)

보고서의 "클래스 다이어그램 / 핵심 클래스 역할 / 객체지향 적용 사례" 항목에 쓸 재료를 정리한 문서.
코드 관계 그래프는 `docs/code-graph.html` (소스를 고친 뒤 `python3 tools/make_graph.py`로 다시 생성).

## 1. 평가 기준 대응

| 평가 항목 | 이 코드에서 보여 줄 곳 |
|---|---|
| 클래스 책임 분리·캡슐화 | 7개 모듈로 분리. `Playfield`는 판과 블록을 밖에 직접 내주지 않고 `tryMove`, `shove` 같은 함수로만 바꿀 수 있음. 게임 상태를 담은 전역 변수 0개 (Mac·Linux 터미널 복원용 파일 내부 변수 2개만 있음) |
| 상속·다형성 확장성 | `Scene`(7종), `Trigger`(3종), `Effect`(10종), `Console`(2종), `Audio`(2종), `GameError`(2종). 상속 27개 |
| 컴포넌트 재사용 (학기 중점) | 저주 = `Trigger` + `Effect` 조합. `PeriodicTrigger` 하나를 7개 방이 재사용. 새 저주는 클래스 추가 없이 `CurseBook`에서 조합만 바꿔 생성 |
| 가독성·일관된 스타일 | 타입 PascalCase, 함수 camelCase, 멤버 `name_`, 상수 `kName`. 파일 하나에 핵심 클래스 하나 |
| 예외 처리 | `GameError` 계층, 데이터 검사(`Castle`, `Curse`, `Trigger`, `Effect` 생성자), `main`에서 종류별 처리, RAII로 콘솔 복원 |
| 스토리와 기믹의 유기적 결합 | 도입(프롤로그) → 전개(1~5방) → 위기(6~9방) → 결말(10방·엔딩). 장이 바뀔 때 장 화면. 방마다 마녀 대사와 저주가 짝을 이룸 |
| 게임 상태 전이 | `Scene` 상태 패턴 (아래 3번) |
| 플레이 안정성 | 원본의 배열 범위 밖 접근 2곳 수정, 로직 테스트, 콘솔 오류 시 안전 종료 |
| 사운드 | `Audio` 인터페이스 + Windows `Beep()` 구현(별도 스레드라 게임이 멈추지 않음) |
| 원시 포인터·전역 변수 지양 | 소유는 `std::unique_ptr`, 빌려 쓰기는 참조. `new`/`delete` 0개 |

## 2. 모듈과 의존 방향

```
app ──────────── main, Game
 └ scene ─────── Scene 7종, RoomPlay, PlayView, StoryView
    ├ curse ──── Curse, Trigger 3종, Effect 10종, CurseBook ──→ core
    ├ story ──── Castle, RoomData, StoryScript
    ├ core ───── Playfield, Board, Tetromino, PieceGenerator, Rules
    └ platform ─ Console(Win/Posix), Audio(Beep/Silent), TextUtil
모두 → common ─ GameError 계층, Color
```

- 화살표는 한 방향만 있다. `core`(게임 규칙)는 화면·키보드·소리를 전혀 모른다 → 규칙만 따로 테스트할 수 있다.
- `platform`만 `windows.h`를 쓴다 → 다른 모듈은 운영체제와 무관하다.
- 그래프의 "의존 방향 검사"가 이 규칙을 소스에서 자동으로 확인한다 (현재 위반 0건).

## 3. 게임 상태 전이 (Scene 상태 패턴)

```mermaid
stateDiagram-v2
    [*] --> Title
    Title --> Prologue: 1 이야기 시작
    Title --> RoomSelect: 2 방 선택
    Title --> [*]: 3 종료
    RoomSelect --> RoomIntro: 방 번호
    RoomSelect --> Title: Esc
    Prologue --> RoomIntro: 1번 방
    RoomIntro --> Play
    Play --> RoomClear: 목표 줄 달성
    Play --> RoomFail: 천장 도달 / 시간 초과
    RoomFail --> GameOver: 쓰러진 왕자 · 문이 닫힘 · GAME OVER
    Play --> Title: 포기
    GameOver --> Play: R 다시 도전
    GameOver --> Title: Q
    RoomClear --> RoomIntro: 다음 방
    RoomClear --> Ending: 10번 방
    Ending --> Title
```

`Game::run()`은 장면 종류를 모르고 아래 세 줄만 반복한다. 장면을 추가해도 `Game`은 바뀌지 않는다.

```cpp
std::unique_ptr<Scene> scene = std::make_unique<TitleScene>();
while (scene) scene = scene->run(context);
```

## 4. 클래스 다이어그램

```mermaid
classDiagram
    direction TB

    class Scene {
        <<abstract>>
        +run(GameContext&) unique_ptr~Scene~
    }
    Scene <|-- TitleScene
    Scene <|-- PrologueScene
    Scene <|-- RoomSelectScene
    Scene <|-- RoomIntroScene
    Scene <|-- PlayScene
    Scene <|-- RoomClearScene
    Scene <|-- RoomFailScene
    Scene <|-- GameOverScene
    Scene <|-- EndingScene

    class RoomPlay {
        -Playfield field_
        -unique_ptr~Curse~ curse_
        -PlayView view_
        +run() Outcome
    }
    PlayScene ..> RoomPlay : 실행
    RoomPlay *-- Playfield
    RoomPlay *-- Curse
    RoomPlay *-- PlayView

    class Playfield {
        -Board board_
        -Tetromino piece_
        -PieceGenerator generator_
        +tryMove(dx) bool
        +tryRotate() bool
        +tryFall() bool
        +lock() LockResult
        +shove(dx) bool
        +raiseGarbage()
        +placePoison() bool
    }
    Playfield *-- Board
    Playfield *-- Tetromino
    Playfield *-- PieceGenerator

    class Curse {
        -unique_ptr~Trigger~ trigger_
        -vector~unique_ptr~Effect~~ effects_
        +update(elapsed, Playfield&) bool
        +onLock(Playfield&) bool
        +applyTo(Rules&)
    }
    Curse *-- "1" Trigger
    Curse *-- "1..*" Effect
    CurseBook ..> Curse : 생성

    class Trigger {
        <<abstract>>
        +update(elapsed) bool
        +notifyLock() bool
        +isActive() bool
    }
    Trigger <|-- PeriodicTrigger
    Trigger <|-- LockCountTrigger
    Trigger <|-- PassiveTrigger

    class Effect {
        <<abstract>>
        +modify(Rules&)
        +trigger(Playfield&)
        +activeText() string
    }
    Effect <|-- NoRotationEffect
    Effect <|-- GravityEffect
    Effect <|-- ShoveEffect
    Effect <|-- HideNextEffect
    Effect <|-- InvertInputEffect
    Effect <|-- PoisonEffect
    Effect <|-- GiantPieceEffect
    Effect <|-- TimeLimitEffect
    Effect <|-- GarbageRowEffect
    Effect <|-- BlackoutEffect
    Effect ..> Rules
    Effect ..> Playfield

    class Console {
        <<abstract>>
        +moveTo(x, y)
        +setColor(fg, bg)
        +write(text)
        +pollKey() optional~Input~
    }
    Console <|-- WinConsole
    Console <|-- PosixConsole

    class Audio {
        <<abstract>>
        +play(Sound) noexcept
    }
    Audio <|-- BeepAudio
    Audio <|-- SilentAudio

    class GameError
    GameError <|-- ConsoleError
    GameError <|-- ConfigError
```

## 5. 핵심 설계와 이유 ("왜 이 구조인가")

### 5-1. 저주 = 발동 조건 + 효과 (컴포지션)
기획서의 10개 저주를 뜯어 보면 두 가지 질문의 조합이다.

| 저주 | 언제 (Trigger) | 무엇을 (Effect) |
|---|---|---|
| 빙결 | 12초마다 4초, 고정하면 해제 | 회전 금지 |
| 폭주 | 10초마다 4초 | 낙하 속도 2배 |
| 돌풍 | 8초마다 한 번 | 블록 오른쪽 1칸 |
| 암흑 장막 | 12초마다 5초 | NEXT 숨김 |
| 반전 | 12초마다 4초 | 좌우 반전 |
| 오염 | 고정 4번마다 | 독 블록 |
| 거인의 조각 | 항상 | 큰 T 25% |
| 시한 저주 | 항상 | 제한 시간 120초 |
| 침식 | 20초마다 한 번 | 방해 줄 |
| 암전 | 12초마다 4초 | 판 숨김 |

저주마다 클래스를 만들면 "N초마다 M초" 계산이 7번 반복된다. 조건과 효과를 따로 만들면
- `PeriodicTrigger` 하나를 7개 저주가 재사용하고,
- 효과도 다른 조건과 다시 묶을 수 있다. 예: 보스 방에 `PeriodicTrigger(15, 5)` + `HideNextEffect` + `InvertInputEffect`를 묶으면 새 저주가 클래스 추가 없이 생긴다 (`CurseBook.cpp`에 한 줄).

### 5-2. Rules: 저주와 플레이 루프를 떼어 놓는 값 객체
`RoomPlay`는 "지금 빙결인가?"를 묻지 않고, 매 프레임 `Rules`(회전 가능, 낙하 배율, NEXT 표시 …)만 본다. 발동 중인 효과가 `modify(Rules&)`로 값을 바꾼다. 그래서 새 효과를 추가해도 `RoomPlay`는 고치지 않는다.

### 5-3. Playfield: 판을 직접 내주지 않는 캡슐화
`board()`는 읽기 전용(`const Board&`)만 준다. 저주도 판을 바꾸려면 `shove`, `raiseGarbage`, `placePoison`을 거쳐야 하고, 이 함수들이 '블록이 판과 겹치면 같이 올리기', '천장을 넘으면 게임오버 표시' 같은 규칙을 지킨다.

### 5-4. Console / Audio 인터페이스
게임 코드는 "어디에 무엇을 그릴지", "무슨 소리를 낼지"만 정한다. Windows 구현은 원본과 같은 `windows.h`/`conio.h`를 쓰고, Mac·Linux 구현은 팀원이 MacBook에서도 개발할 수 있게 해 준다. 소리가 안 나는 환경에서는 `SilentAudio`(아무것도 안 하는 구현)로 바꿔 끼운다.

### 5-5. 예외 처리 방침
- **복구할 수 없는 문제는 예외로 알린다**: 콘솔이 없음(`ConsoleError`), 방·저주 데이터가 잘못됨(`ConfigError`), 범위 밖 방 번호(`std::out_of_range`). `main`이 종류별로 받아 메시지를 출력하고 종료 코드를 다르게 돌려준다.
- **데이터는 만들 때 검사한다**: `Castle` 생성자가 방 10개의 목표 줄·속도·확률을, `Curse`·`Trigger`·`Effect` 생성자가 각자 값을 검사한다. 잘못된 값으로 게임이 시작되지 않는다.
- **부가 기능은 실패해도 게임을 멈추지 않는다**: `Audio::play`는 `noexcept`, 소리 준비에 실패하면 `SilentAudio`로 진행.
- **자원은 RAII로 정리한다**: `WinConsole`/`PosixConsole` 소멸자가 커서·색·터미널 설정을 복원하고, `BeepAudio` 소멸자가 스레드를 정리한다. 예외로 빠져나가도 소멸자는 호출된다.

## 6. 원본 C 코드 → 새 구조

| 원본 | 새 위치 |
|---|---|
| `total_block[21][14]` | `Board::cells_` (`CellType`으로 독·방해 줄 구분) |
| `block[7][4][4][4]` | `Tetromino::kShapes` (+ 거인의 조각) |
| `block_shape/angle/x/y` 전역 | `Tetromino` 멤버 |
| `STAGE stage_data[10]` | `RoomData` (`Castle.cpp` 표) |
| `strike_check()` | `Board::collides()` |
| `merge_block()` | `Board::merge()` → `Playfield::lock()` |
| `check_full_line()` | `Board::fullLines()`/`removeLine()` + `PlayView::animateLineClear()` |
| `move_block()` 반환 0/1/2 | `Playfield::tryFall()` + `lock()` + `isToppedOut()` |
| `make_new_block()` | `PieceGenerator::next()` |
| `block_start()` | `Tetromino::resetPosition()` |
| `show_*` 출력 함수들 | `PlayView`, `StoryView` |
| `show_logo`, `input_data`, `show_gameover` | `TitleScene`, `RoomSelectScene`, `GameOverScene` |
| `gotoxy`, `SetColor`, `_kbhit`, `_getche`, `Sleep` | `Console` 인터페이스 |
| `main()`의 이중 루프 | `Game::run()`(장면 반복) + `RoomPlay::run()`(플레이 루프) |

### 원본에서 고친 문제
- `strike_check`: 블록이 판 위(y < 0)일 때 배열 밖 읽기 → `Board::at()`에서 판 위쪽은 빈칸 처리
- `merge_block`: y < 0일 때 배열 밖 쓰기 → 천장 위로 걸치면 게임오버
- 레벨업 후 외벽 색·STAGE 숫자가 한 박자 늦게 바뀜 → 방이 바뀌면 화면 전체를 새로 그림
- `_getche()` 에코 때문에 `gotoxy(77,23)`으로 커서를 치우던 방식 → `_getch()` + 커서 숨김
- 착지할 때마다 판 전체를 다시 그려 깜빡임 → 바뀐 칸만 다시 그림
- `rotate_block()`(빈 함수), `printed_text`(항상 0) 등 죽은 코드 제거

## 7. 역할 분담 제안 (모듈 = 담당 단위)

| 모듈 | 담당 | 다른 모듈과 맞출 인터페이스 |
|---|---|---|
| platform | 팀원 1 | `Console`, `Audio` |
| core | 팀원 2 | `Playfield` 공개 함수, `Rules` |
| curse | 팀원 3 | `Trigger`, `Effect` (core의 `Playfield`·`Rules`만 사용) |
| story + scene | 팀원 4 | `Scene`, `GameContext` |
| app + 통합 | 팀장 | `Game` |

모듈 사이는 위 인터페이스로만 연결되어 있어서, 인터페이스만 먼저 합의하면 각자 따로 개발할 수 있다.
