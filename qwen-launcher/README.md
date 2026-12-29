# Qwen Launcher — 초경량 로컬 Qwen 데스크톱 런처 (v1.1)

사내망 로컬 Qwen 전용 **순수 C++20 / Qt6** 독립 데스크톱 앱입니다.
Electron·외부 JS 없음, 텔레메트리/업데이트 체크 0건, **Base URL을 비우면
네트워크 요청 0건(100% 오프라인)** 입니다.

## 주요 기능

- **Qwen 아이콘·브랜드 적용**: `resources/qwen_launcher_256.png` / `.ico`
  (창 아이콘, 트레이 아이콘, 완료 배지 ● 오버레이).
- **프레임리스 피클 스타일 UI**: 상단 바 없이 채팅이 창 맨 위부터 가득 참.
  왼쪽 위 플로팅 알약(`✎` 새 대화 · `⚙` 설정), 오른쪽 위 `─ □ ×`.
  첫 실행처럼 Base URL이 비어 있으면 경고 배지 대신
  `처음이면 ⚙에서 Base URL을 입력하세요` 한 줄 안내만 조용히 표시합니다.
- **말풍선 채팅**: 사용자 보라(`#8B5CF6`) 버블 + 전송 상태(`✓ 대기 중` /
  `✓✓` / `! 재시도`), Qwen 응답 다크 버블 + 신택스 컬러 코드블록 + 복사.
  스트리밍 중에는 180ms 간격으로 마지막 블록만 증분 갱신합니다.
- **SSE 스트리밍 + 큐잉**: 답변 중에도 입력창이 잠기지 않고 계속 전송 가능
  (`대기 중` → 자동 이어서 처리). `■`/`Esc`로 즉시 중단.
  응답 중 `✎` 새 대화를 누르면 한 번 더 누르라는 1줄 확인을 띄웁니다.
- **하단 입력창**: `+` 파일 첨부, 드래그&드롭 파일/폴더, `Enter` 전송 /
  `Shift+Enter` 줄바꿈. 입력창이 비어 있고 응답 중일 때만 `■` 표시.
- **v1.1 실행 모드 (도구 프로토콜)** — `⚙` 설정 안의 실행 모드에서 전환:
  - **확인 후 실행 (기본)**: Qwen이 제안한 명령·파일 수정 diff를 접이식
    한 줄 카드로 먼저 보여 주고 `[실행 ▶]`을 눌러야만 수행합니다.
  - **자율 실행 모드 (Auto)**: 최대 N스텝(기본 8, 1~32 설정)까지 자동으로
    `read_file` / `list_dir` / `search` / `write_file` / `edit_file` /
    `run` (Python·터미널) / `run_make`(SSH 매핑 포함) 도구를 실행합니다.
  - **안전 가드레일**: 작업 폴더 밖 경로(`..`, 외부 절대경로, 심볼릭 링크)
    차단, `rm -rf` / `format` / `mkfs` / `shutdown` / 열려 있는
    PowerPoint·Excel·Word 강제 종료(`taskkill`, `pkill`) 차단, 명령 타임아웃
    및 ■ 중단, 출력 크기 상한, 수정 전 `.bak` 자동 백업 + `↩ 되돌리기`.
  - **PPT/Excel 규칙 기본 내장**: `python-pptx` / `openpyxl` 순수 파일 편집과
    새 파일명(`_v2`) 저장을 프롬프트에 포함합니다.
  - **토큰 절약**: 긴 도구 출력은 에러·요약 핵심 줄 + 머리/꼬리만 압축해
    모델에 반환하고, 실행 로그·변경 파일 목록은 접이식 카드에 둡니다.
- **작업 상태 말풍선**: `••• 생각 중…` / `로그 스캔 중…` / `도구 실행 중…`
  / `make 실행 중…` (+ `· 대기 N건`) 표시.
- **⚙ 설정(이 PC에 저장)**: Base URL(기본 비어 있음), API Key(마스킹),
  Model ID + 모델 목록 불러오기(`GET /v1/models`), Thinking 모드(기본 OFF),
  Max Tokens, Temperature, 연결 테스트(응답 ms), 응답 스타일 프리셋 4개
  (`초간단` / `RTL 디버그` / `문서·메일 요약` / `직접 입력`), 실행 모드,
  작업 폴더, SSH 호스트·경로 매핑.
- **대화 기록**: 이 PC에 로컬 저장(목록용 작은 요약 파일 + 본문 파일).
  이전 대화 열기 · 개별 삭제 · 전체 삭제(인라인 2단계 확인). 저장 실패 시 안내.
- **발표 안전 알림**: 기본은 조용한 알림(창/트레이 아이콘 완료 점 ● +
  작업표시줄 깜빡임)만, OS 토스트 팝업은 기본 OFF 토글.
- **Vivado/Sim 로그 자동 발췌**: 로그 파일 드롭 또는 메시지에 폴더 경로
  포함 시 `*.log`, `*.rpt`, `*.jou`에서 에러 줄 + 앞뒤 3줄만 수 KB로 압축.
  큰 파일은 청크 스트리밍 + CP949 폴백, 스캔은 백그라운드 스레드에서 실행.
- **안전한 make 재실행**: `make` 요청은 한국어 실행 요청·경로+make·`$ make`
  같은 명확한 패턴만 감지합니다(영어 문장 속 "make sure / make a summary"
  등은 가로채지 않음). 확인 모드에서는 경로·명령 카드에서 `[실행 ▶]`을
  눌러야만 실행하고, Auto 모드에서는 즉시 실행합니다. Linux SSH 설정 시
  `ssh -o BatchMode=yes -o ConnectTimeout=10`로 원격 실행.
- **확대/축소**: 채팅에서 `Ctrl+마우스 휠`(9~24px), `Ctrl+0` 기본 크기.

## 빌드

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_PREFIX_PATH=/path/to/Qt6
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

요구사항: CMake 3.21+, C++20 컴파일러(GCC/MSVC), Qt6
(Core, Gui, Widgets, Network, Test, Concurrent).

## 실행

```bash
./build/qwen-launcher            # 앱 실행
./build/qwen-launcher --version  # Qwen Launcher 1.1.0
./build/qwen-launcher --self-test
```

Linux 포터블 패키지 생성:

```bash
bash scripts/make_linux_portable.sh build dist qwen-launcher-linux-x64
bash scripts/test_linux_portable.sh qwen-launcher-linux-x64.tar.gz
```

## 정적 규칙 검사

```bash
python3 scripts/verify_code_rules.py   # 150줄/80칸/if 중첩 0/CMake 등록 PASS
```

## 데이터 위치

- 설정: `QStandardPaths::AppDataLocation/settings.ini`
  (또는 `QWEN_LAUNCHER_DATA_DIR`)
- 대화: 같은 폴더 아래 `chats/*.json` + `chats/*.meta`
- API Key는 이 PC의 설정 파일에만 저장되며 코드·GitHub에 하드코딩되지 않습니다.
