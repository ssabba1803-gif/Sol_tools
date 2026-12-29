# Sol Dim v1 — 창별 클릭-통과 다크 오버레이 트레이 유틸

자체 다크 모드가 없는 사내 메신저·회사 웹 브라우저 같은 밝은 Windows 창
위에 **클릭이 그대로 통과하는 반투명 다크 오버레이**를 얹어 눈부심을 줄이는
초경량 상주 유틸입니다. C++20 / Qt6, 외부 런타임·네트워크 없음.

## 보안 안전 원칙 (대상 프로그램 무수정)

- 대상 프로세스에 대한 **DLL 인젝션 · 후킹 · 메모리 패치 · 파일 수정 0건**.
- 대상 창은 **읽기 전용 API**로만 조회합니다:
  `EnumWindows`, `GetWindowTextW`, `GetWindowThreadProcessId`,
  `GetWindowRect`, `IsIconic`, `IsWindowVisible`.
- 어둡게 보이는 것은 **우리 프로세스가 소유한 별도 오버레이 창**
  (`WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE`)
  뿐이며, 마우스·키보드·스크롤 입력은 100% 아래 창으로 통과합니다.
- 자체 다크 모드가 있는 앱에는 필요 없고, 픽셀 반전이 아닌 **눈부심 완화
  틴트**입니다(한계 정직 고지).

## 핵심 기능

- **작업표시줄 버튼 0개 · 트레이 상주**: 메인 창 없음. 시계 옆 시스템
  트레이(`^`)에만 상주하며, 트레이 아이콘 왼쪽 클릭 또는 **`F7`**로 작은
  다크 설정 팝업을 열고 닫습니다 (Windows 11 트레이 숨김 대비).
- **전역 단축키 (변경 가능)**:
  - `F7` — 설정 팝업 열기/닫기 토글 (기본값)
  - `Ctrl+Alt+D` — 오버레이 전체 ON/OFF (기본값)
  - `F1`~`F24` 외에는 `Ctrl`/`Alt`/`Shift`/`Win` 보조키 1개 이상 필요
- **Windows 시작 시 자동 실행 기본 ON**:
  `HKCU\Software\Microsoft\Windows\CurrentVersion\Run` 의 `SolDim` 값.
- **실시간 창 추적 (`WindowTracker`, 순수 로직 분리)**:
  - 창 제목/프로세스명 부분일치 규칙 (`QSettings` INI 영구 저장)
  - 이동·크기 변경·최소화·닫기 즉시 추종 (30ms 폴링, 변경분만 반영)
  - **z-order 가시 영역 계산**: 대상 창 위로 다른 창이 올라오면 그 영역을
    제외해 다른 창은 절대 어둡게 하지 않음
- **설정 팝업**:
  - 어둡기 슬라이더 `10% ~ 70%` (기본 `35%`)
  - 색감 프리셋 `중립 다크` / `따뜻한 앰버` / `살짝 보라`
  - 현재 열린 창 목록에서 원클릭 추가/제거 + 규칙 직접 입력
    (`title:`, `process:` 접두사 지원, 없으면 둘 다 부분일치)
  - 단축키 변경(충돌·중복 검사), 자동 실행 토글, 종료 버튼
- **디자인**: Pickle Purple (`#8B5CF6` / `#A78BFA`) + 다크 배경 + 라운드 모서리

## 구성

| 경로 | 내용 |
| --- | --- |
| `src/core/` | 순수 로직: 규칙 매칭, 사각형/z-order 클리핑, 어둡기·색감 계산, 단축키 파싱·충돌, 설정 저장/복원, 창 추적기, 후보 목록 |
| `src/platform/` | `WindowBackend` 경계. Windows 구현(`Win32Backend`)과 비Windows 안전 스텁(`StubBackend`) |
| `src/ui/` | 트레이, 설정 팝업, 규칙 선택 화면, 테마, 아이콘 |
| `src/app/` | `SolDimApp` 컨트롤러와 `main.cpp` |
| `tests/` | `ctest` 로직·단일 인스턴스·앱 9종 + 오프스크린 스모크 캡처 |

## 빌드 · 테스트

요구사항: CMake 3.21+, C++20 컴파일러(GCC/MSVC), Qt6
(Core, Gui, Widgets, Test).

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_PREFIX_PATH=/path/to/Qt6 -DSD_WERROR=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
QT_QPA_PLATFORM=offscreen ./build/tests/sol_dim_smoke build/smoke
python3 scripts/verify_code_rules.py
```

스모크는 설정 팝업(`01_settings_popup.png`)과 규칙 선택 화면
(`02_rule_picker.png`)을 캡처합니다.

## 실행 (Windows)

```powershell
.\SolDim.exe            # 트레이 상주 시작 (자동 실행 기본 ON)
.\SolDim.exe --version  # Sol Dim 1.0.0
```

- `F7`: 설정 팝업 토글 / `Ctrl+Alt+D`: 오버레이 ON/OFF
- 설정 파일: `%APPDATA%\SolDim\SolDim\settings.ini` (QSettings INI)
- 종료: 트레이 메뉴 → 종료, 또는 설정 팝업 하단 `종료`

## 한계

- Linux/macOS에서는 Win32 계층이 스텁으로 대체되어 실제 오버레이·단축키·
  자동 실행은 동작하지 않습니다(순수 로직 테스트와 팝업 렌더링만 가능).
- Windows에서는 창 열거는 30ms 주기 폴링이며, 대상 창이 다른 모니터로
  옮겨진 순간에도 같은 주기로 추종합니다.
- UWP/패키지 앱 등 일부 창은 프로세스명이 호스트 프로세스로 보일 수
  있으므로 그런 앱은 제목 규칙(`title:`)으로 추가하는 것이 안전합니다.
