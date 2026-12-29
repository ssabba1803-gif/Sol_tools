# Sol Editor

초경량·초고속 네이티브 **C++20 + Qt6 Widgets** RTL 코드 에디터 v1.2.
Verilog / SystemVerilog / Makefile / Markdown / `.sdc` `.xdc`를 VS Code Dark+
스타일로 보여 주고 직접 고쳐 저장합니다. 웹뷰·JS 없이 순수 Qt
`QSyntaxHighlighter`로 동작합니다.

## v1.2 기능

- **풀블리드 오버랩 UI**: 별도 상단 바 없이 탭·에디터가 창 최상단 픽셀부터 시작.
  우측 상단 반투명 캡슐 `[ ≡ ] [ ─ ] [ □ ] [ × ]`가 코드 위에 떠 있고,
  **`≡` 하나로 모든 메뉴**(파일 열기 · 폴더 열기 · 트리 토글 · 빠른 열기 `Ctrl+P` ·
  비교 열기 `Ctrl+Shift+D` · 단축키 설정 `F1` · `verilog-toolbox` 경로 · 도움말)를
  통합합니다. 창 이동은 최상단 투명 드래그 영역이나 빈 탭 영역으로 합니다.
  에디터 오른쪽 여백을 확보해 캡슐이 첫 줄 코드를 가리지 않습니다.
- **`F12` 정의 이동 + `Alt+←` / `Alt+→` 히스토리**: 신호(`wire`/`reg`/`logic`/포트)·
  `module`·`` `define `` 선언 위치로 즉시 점프. 현재 파일 우선 → 열린 폴더 백그라운드
  심볼 인덱스(Myers/Patience 기반 아님 — 선언 스캐너) 순으로 찾고, 이동 경로를
  히스토리에 쌓아 `Alt+←`/`Alt+→`로 오갑니다.
- **`Ctrl+P` 빠른 파일 열기**: 폴더 전체 파일 목록을 백그라운드 스캔, 부분 문자열
  퍼지 매칭으로 즉시 필터(`매치 N개 (전체 M개)`). 바이너리 파일은 `[BIN]`으로
  자동 구분해 뒤로 배치합니다. ↑/↓ 선택 · `Enter` 열기 · `Esc` 닫기.
- **좌우 Split Diff 비교**: 드래그&드롭(2개 동시 또는 좌/우 패널에 개별 드롭) ·
  트리 우클릭(`비교 기준으로 선택` / `비교하기`) · `Ctrl+Shift+D` 3가지 진입.
  - 비교 모드 2종: **`[줄 고정]`**(같은 줄 번호 1:1) | **`[스마트 정렬]`**
    (`Myers` 앵커 + 유사도 줄 짝짓기 + 빈 줄 보정 + 단어 단위 인라인 강조).
  - `▲ 이전` / `▼ 다음` 차이점 점프(`차이 N곳 · i/N`), **`공백 무시`** 토글.
  - **`실시간`** 토글: 디스크에서 파일이 바뀌면(저장·재생성) 스크롤 위치를 유지한 채
    Diff를 자동 재계산합니다. 좌우 스크롤은 정렬 행 기준으로 동기화됩니다.
- **호버 미니 팁 (폭 계산 · 진수 변환 · 포트·파라미터 정보)**: 코드 위에 마우스를
  잠시 올리면 계산기 없이 작은 말풍선으로 표시합니다.
  - `[MSB:LSB]` → 비트 폭 (`[31:12]` → `20 bits`).
  - Verilog 리터럴(`16'h1F40`, `8'b1010_0101`, `32'd8000`, `0x1F40`) →
    `DEC / HEX / BIN` 동시 표시.
  - 인스턴스 포트(`.rstn(...)`) → 원본 모듈의 `direction [msb:lsb]` 표시.
  - `parameter` / `localparam` / `` `define `` 이름 → 정의 식 + 계산 값
    (`8 * 4 = 32 (0x20)`), 다른 파라미터 참조·`$clog2()` 지원.
- **`F2` 줄 북마크**: `Ctrl+F2` 토글(줄 번호 옆 보라 점), `F2` 다음, `Shift+F2` 이전.
- **세션 자동 복원**: 종료 시 열린 탭 · 활성 탭 · 파일별 커서/스크롤 · 북마크 ·
  폴더를 `QSettings`에 자동 저장하고 재실행 시 그대로 복원합니다. 삭제·이동된 파일은
  조용히 건너뜁니다.
- **VS Code 편집 단축키 (모두 `F1`에서 리바인딩 가능, 단일 `Ctrl+Z` 원복)**:
  - `Ctrl+Alt+↑/↓`: 현재 커서 열 기준 위/아래 줄에 멀티 커서 추가 (`Esc` 해제).
  - `Alt+↑/↓`: 현재 줄(또는 선택 줄 블록) 위/아래로 이동.
  - `Shift+Alt+↑/↓`: 현재 줄/선택 줄 위/아래로 복제.
  - `Ctrl+Shift+K`: 클립보드를 건드리지 않고 현재 줄/선택 줄 삭제.
  - `Ctrl+/`: 현재 줄/선택 줄 `//` 주석 토글.
  - `Ctrl+D`: 커서 단어(또는 선택 텍스트)의 다음 출현을 멀티 선택으로 하나씩 추가해
    신호명을 한꺼번에 수정.
- **세로 블록 멀티 커서**: `Ctrl+Alt+↑/↓`, 휠(가운데) 버튼 드래그 또는
  `Shift+Alt`+드래그. 여러 줄 동시 타이핑·`Backspace`/`Delete`·`Ctrl+C/X/V`·
  방향/`Home`/`End` 이동, `Esc` 또는 일반 클릭으로 해제.

## v1.1 기능 (유지)

- **초미니멀 프레임리스 UI**: 상단에 파일·폴더 버튼 열 대신 `≡` 통합 메뉴 캡슐.
  하단 상태바·툴바 없음. 좁아지면 경로를 앞쪽 `…`로 줄여 표시(툴팁 전체 경로).
- **탐색기 트리**: 지연 로딩 트리, 드래그 리사이즈, `Ctrl+B`, 클릭으로 파일 열기,
  1,500개 제한 안내.
- **RTL 자동 줄맞춤 (`Alt+A`)**: 포트·선언·인스턴스 포트 연결·`assign`·줄 끝 `//`
  주석 열 정렬. 문자열·블록 주석 내부는 건드리지 않고 `Ctrl+Z` 1회로 원복.
- **`F1` 단축키 보기·직접 변경**: 행 클릭 후 키 조합 입력 즉시 적용·저장, 충돌 경고,
  `기본값 복원`.
- **폴더 전체 찾기·바꾸기 (`Ctrl+Shift+F` / `Ctrl+Shift+H`)**: 백그라운드 검색,
  파일별 체크박스 미리보기 후 선택 파일만 일괄 적용, 최대 50,000건 안내.
- **바이너리 파일 인라인 안내**, **인코딩 보존**(UTF-8/BOM/UTF-16/CP949/Latin-1),
  **`verilog-toolbox` 우클릭·메뉴 연동**, **신호 강조**(더블클릭 전체 강조,
  우클릭 6색 박스), **대용량 방어**(20,000줄/1.5MB 초과 시 구문 강조 생략),
  **무설치 포터블**(Windows `.zip`, Linux `tar.gz`).

## 기본 단축키 (F1에서 변경 가능)

| 동작 | 기본 키 | 동작 | 기본 키 |
| --- | --- | --- | --- |
| 저장 | `Ctrl+S` | 파일 열기 | `Ctrl+O` |
| 찾기 | `Ctrl+F` | 폴더 열기 | `Ctrl+Shift+O` |
| 바꾸기 | `Ctrl+H` | 탐색기 트리 | `Ctrl+B` |
| 줄 이동 | `Ctrl+G` | 빠른 파일 열기 | `Ctrl+P` |
| RTL 줄맞춤 | `Alt+A` | 좌우 비교 열기 | `Ctrl+Shift+D` |
| 탭 닫기 | `Ctrl+W` | 다음 탭 | `Ctrl+Tab` |
| 폴더 전체 찾기 | `Ctrl+Shift+F` | 폴더 전체 바꾸기 | `Ctrl+Shift+H` |
| 단축키 보기 | `F1` | 정의로 이동 | `F12` |
| 이전 위치로 | `Alt+←` | 다음 위치로 | `Alt+→` |
| 위 줄에 커서 추가 | `Ctrl+Alt+↑` | 아래 줄에 커서 추가 | `Ctrl+Alt+↓` |
| 현재 줄 위로 이동 | `Alt+↑` | 현재 줄 아래로 이동 | `Alt+↓` |
| 현재 줄 위로 복제 | `Shift+Alt+↑` | 현재 줄 아래로 복제 | `Shift+Alt+↓` |
| 줄 주석 토글 | `Ctrl+/` | 다음 같은 단어 선택 | `Ctrl+D` |
| 현재 줄 삭제 | `Ctrl+Shift+K` | 다음 일치 | `F3` / `Shift+F3` |

`F2` 다음 북마크 · `Shift+F2` 이전 북마크 · `Ctrl+F2` 북마크 토글 ·
`Esc` 멀티 커서 해제 · `Ctrl+휠` 확대/축소 · `Ctrl+0` 크기 초기화 ·
`Tab`/`Shift+Tab` 들여쓰기 · `Enter` 자동 들여쓰기 ·
`Ctrl+C`/`Ctrl+X`(선택 없음) 현재 줄 복사/잘라내기.

## 빌드

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
QT_QPA_PLATFORM=offscreen ctest --test-dir build --output-on-failure
python3 scripts/verify_code_rules.py
```

Linux 포터블 아카이브:

```bash
bash scripts/make_linux_portable.sh build dist sol-editor-linux-x64
bash scripts/test_linux_portable.sh dist/sol-editor-linux-x64.tar.gz
```

## 실행 (Linux 포터블)

```bash
tar -xzf sol-editor-linux-x64.tar.gz
cd sol-editor-linux-x64
./run.sh                 # 또는 ./sol-editor
./run.sh --help
```

## CI

- `.github/workflows/linux-tests.yml`: 코드 규칙 검사 → GCC `-Werror` 빌드 → `ctest`
  → 오프스크린 스크린샷(`rtl_editor_smoke`, `rtl_editor_smoke_v12`) → Linux 포터블
  `sol-editor-linux-x64.tar.gz` 빌드/검증/업로드
- `.github/workflows/windows-build.yml`: MSVC x64 Release → `ctest` → `windeployqt`
  → `sol-editor-win64.zip` 아티팩트 업로드
