# 마녀의 성 테트리스 (Witch's Castle Tetris)

객체지향프로그래밍 기말 팀 프로젝트 개인 초안 (김재섭).
원본 C 콘솔 테트리스를 C++ 객체지향 구조로 다시 설계하고, 11/14 회의에서 확정한 '마녀의 방' 기믹 10개를 넣었다.

- 방 1개 = 스테이지 1개. 목표 줄을 지우면 봉인문이 열리고 다음 방으로 넘어간다.
- 왕자는 능력 없음. 방마다 마녀의 저주만 걸려 있다.
- 이야기 흐름: 도입(프롤로그) → 전개(1~5방) → 위기(6~9방) → 결말(10방·엔딩)
- 실패하면 그 방부터 다시 도전할 수 있다.

설계 설명은 [docs/DESIGN.md](docs/DESIGN.md), 코드 관계 그래프는 `docs/code-graph.html`(브라우저로 열기).

## 빌드

### Windows (Visual Studio 2022)
`WitchCastleTetris.sln`을 열고 Ctrl + F5. (C++17, `src` 포함 경로 설정이 이미 되어 있음)

CMake로 열어도 된다: Visual Studio → 폴더 열기 → 이 폴더 선택.

### Mac / Linux
```bash
cmake -S . -B build && cmake --build build
./build/WitchCastleTetris
```
터미널 창은 가로 80칸, 세로 25줄 이상(35줄 이상이면 플레이 화면에 마녀와 왕자가 나온다). Mac·Linux에서는 효과음이 나지 않는다.

## 조작

| 키 | 동작 |
|---|---|
| ← → | 이동 |
| ↑ | 회전 |
| ↓ | 한 칸 내리기 |
| Space | 바로 떨어뜨리기 |
| P | 일시정지 |
| Esc | 포기 (Y/N 확인) |

타이틀의 **2. 방 선택**으로 원하는 방부터 바로 시작할 수 있다 (발표 시연용).

## 폴더 구조

```
src/
  common/    GameError(예외 계층), Color
  platform/  Console(Win/Posix), Audio(Beep/Silent), 한글 폭 계산      ← windows.h는 여기만
  core/      Playfield, Board, Tetromino, PieceGenerator, Rules       ← 게임 규칙, 입출력 없음
  curse/     Curse, Trigger 3종, Effect 10종, CurseBook              ← 마녀의 저주
  story/     Castle(방 10개 데이터), StoryScript(대사)
  scene/     Scene 7종(상태 전이), RoomPlay(플레이 루프), PlayView, StoryView
  app/       Game, main
assets/      sprites/*.txt (캐릭터), sprites/doors/*.txt (방 문) 도트 그림, 실행할 때 읽음
docs/        DESIGN.md, code-graph.html
tools/       make_graph.py (소스 → 그래프 생성)
```

의존 방향은 `app → scene → (curse → core), story, platform → common` 한 방향뿐이다.

## 그림 고치기

`assets/sprites/`(캐릭터)와 `assets/sprites/doors/`(방 문)의 txt 파일을 메모장으로 고치고 게임을 다시 켜면 된다. 다시 빌드하지 않아도 된다. 형식은 파일 머리말에 있다.
실행 파일만 따로 옮길 때는 `assets` 폴더도 실행 파일 옆에 같이 둔다.

## 기믹 구현 위치

모든 저주는 `src/curse/CurseBook.cpp`에서 **발동 조건(Trigger) + 효과(Effect)** 조합으로 만든다.

| 방 | 저주 | 발동 조건 | 효과 | 목표 줄 |
|---|---|---|---|---|
| 1 얼음 | 빙결 | `PeriodicTrigger(12, 4, 고정 시 해제)` | `NoRotationEffect` | 5 |
| 2 화염 | 폭주 | `PeriodicTrigger(10, 4)` | `GravityEffect(2.0)` | 6 |
| 3 폭풍 | 돌풍 | `PeriodicTrigger(8, 0)` | `ShoveEffect(+1)` | 7 |
| 4 어둠 | 암흑 장막 | `PeriodicTrigger(12, 5)` | `HideNextEffect` | 8 |
| 5 거울 | 반전 | `PeriodicTrigger(12, 4)` | `InvertInputEffect` | 8 |
| 6 독 | 오염 | `LockCountTrigger(4)` | `PoisonEffect` | 9 |
| 7 돌 | 거인의 조각 | `PassiveTrigger` | `GiantPieceEffect(25)` | 10 |
| 8 시간 | 시한 저주 | `PassiveTrigger` | `TimeLimitEffect(120)` | 10 |
| 9 심연 | 침식 | `PeriodicTrigger(20, 0)` | `GarbageRowEffect` | 10 |
| 10 마녀 | 암전 | `PeriodicTrigger(12, 4, 대기는 암전 후부터)` | `BlackoutEffect` | 12 |

방 데이터(목표 줄, 낙하 속도, 테마 색, 마녀 대사)는 `src/story/Castle.cpp`, 이야기 문장은 `src/story/StoryScript.cpp`에서 고친다.

## 참고
- 블록 모양 배열은 원본 `block[7][4][4][4]` 분석 내용을 기준으로 옮겼다. 원본과 회전 순서가 다르면 `src/core/Tetromino.cpp`의 0~6번만 원본 값으로 바꾸면 된다.
- 소스를 고친 뒤 그래프를 갱신하려면 `python3 tools/make_graph.py`.
