# Sol Mail — 초경량 로컬 AI 메일 비서

Windows 사내 PC용 **순수 C++20 / Qt6 Widgets + SQLite FTS5** 메일 읽기·분류·백업
전용 비서입니다. WebView2·브라우저 엔진 없이 HTML/표/인라인 이미지를 미리보고,
목록·열기·검색을 50ms 이내로 처리합니다. 발송 기능은 없습니다(답장이 필요하면
`Outlook에서 열기` 버튼만 제공).

## 핵심 기능

- **초고속 로컬 캐시 + FTS5 검색**: SQLite FTS5(unicode61) 키워드 검색, `[보낸사람]`
  `[받는사람]` `[첨부]` 원클릭 필터 칩, LLM 미연결 시에도 100% 동작.
- **우측 미리보기**: QTextBrowser 기반 HTML/표/인라인(`cid:`) 이미지 렌더링,
  외부 추적 이미지는 기본 차단(`이미지 표시` 1클릭으로 허용).
- **다크 테마 기본 + `원본(흰색)` 1클릭 토글**: HTML 색·배경을 눈 편한 다크로
  자동 변환하고, 깨지는 표·뉴스레터만 원본 흰색으로 전환.
- **첨부파일 인라인 미리보기**: `.png/.jpg` 썸네일, `.txt/.log/.v/.md` 즉시 열람,
  `.pdf/.pptx/.xlsx` 원클릭 열기. 첨부 섹션은 `첨부 N`만 표시.
- **2단 폴더 사이드바(접기/펼치기)**:
  - `서버 메일함`: 받은편지함 · 보낸편지함 · 기타 동기화 폴더(하위 트리)
  - `백업 · AI 분류`: 🔴 지금 볼 것 · 🟡 대기 중 · ⚪ 참고 · 공지 · 전체 백업 ·
    월요 정리 후보 (각 항목 건수 표시, 클릭 즉시 필터)
  - 패널 전체 접기/펼치기 버튼(`‹`/`›`)과 섹션 접기 지원, 패널 상태 QSettings 기억.
- **목록 보기 전환 `[날짜별] | [AI 추천순]`**:
  - 날짜별: 오늘 / 어제 / 이번 주 / 이전 섹션 헤더
  - AI 추천순: 🔴 지금 볼 것 → 🟡 대기 중 → ⚪ 참고 · 공지 → 분류 전
  - 마지막 선택 모드는 QSettings(`ui/listMode`)에 저장.
- **플러그형 `IMailSource`**:
  - `ClassicOutlookComSource` (Windows COM, Outlook 세션 재사용 — 비밀번호 저장 0)
  - `EmlFolderSource` (`.eml` 폴더: 루트=INBOX, `Sent/`=보낸편지함, 기타 하위 폴더)
  - `ImapSource` (Exchange·IMAP: LOGIN 연결 테스트, **인증 실패 1회 즉시 중단**)
- **동기화 기본값**: 받은편지함 + 보낸편지함(+사용자 추가 폴더). 보낸 메일도 백업과
  FTS5 검색, `[받는사람]` 필터에 포함됩니다.
- **자동 증분 백업**: `sol-mail --backup-now` 헤드리스 CLI(Windows 작업 스케줄러
  등록). 자정 00:00 기본, PC가 꺼져 있으면 켜져 있는 다음 실행에서 `last_backup_at`
  이후 밀린 메일을 한 번에 증분 백업(중복 0). 표준 `.eml` + 첨부
  `attachments/YYYY/MM/` 저장 + `VACUUM INTO` DB 단일 스냅샷.
- **SHA-256 중복 제거**: 같은 첨부가 여러 메일에 와도 디스크에 1번만 저장하고
  SQLite에서 모든 메일에 링크.
- **영구 보관 + 월요 정리 브리핑**: `sol-mail --weekly-cleanup-scan`(월요 06:00)이
  중복 첨부·구버전 메일·오래된 알림·대용량 첨부 후보만 제시. 자동 삭제 0,
  사용자가 후보 카드에서 허락한 항목만 압축/삭제.
- **로컬 Qwen AI (OpenAI 호환, Sol Chat 설정 호환)**: `/v1/chat/completions`,
  `enable_thinking=false`(Thinking OFF), 타임아웃 클램핑 1~3600초·취소 안전.
  새 메일 백그라운드 분류(🔴/🟡/⚪ + 한 줄 요약 + 프로젝트 태그), 자연어 검색
  (Qwen이 키워드·발신자·날짜 추출 → FTS5). Base URL 비우면 네트워크 요청 0.
  회사 안전 기본값 `SOL_MAIL_BLOCK_REMOTE_LLM=ON`(127.0.0.1/localhost/::1만 허용).
- **조용한 중요 알림**: 새 `🔴 지금 볼 것` 메일만 작업표시줄 아이콘 배지 ● +
  `QApplication::alert`(창 비활성 시). OS 토스트 팝업은 기본 OFF(`⚙ 백업 · 정리`에서
  선택). 메일을 읽거나 창을 활성화하면 배지 자동 해제.
- **비밀번호 월 1회 변경 대응**:
  - Classic Outlook COM: 인증 세션 재사용, 비밀번호 재입력 불필요
  - Exchange·IMAP: 인증 오류 1회 감지 시 즉시 잠금(재시도 0회, AD 계정 잠김 방지),
    상단 `🔑 비밀번호 변경 필요` 배너 → 클릭 시 비밀번호 칸 포커스.
    비밀번호는 설정 파일·로그·소스에 남기지 않음(Windows DPAPI, Linux/테스트는
    메모리 전용 스토어). 마지막 변경일 기준 28일 경과 시 갱신 안내.
- **`⚙` 설정 드로어(3탭)**: `메일 계정` / `AI (LLM)` / `백업 · 정리`.
  비서 대화로 일정 변경: `sol-mail --apply-command "백업 새벽 2시로 바꿔 줘"`.
- **초간결 UI**: 상단 좌측에 앱 아이콘과 패널 토글(`‹`)만, 검색바·필터 칩·`⚙`·
  창 버튼. `Ctrl+휠`로 미리보기 확대/축소.

## 빌드

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_PREFIX_PATH=/path/to/Qt6 -DSOL_MAIL_WERROR=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
QT_QPA_PLATFORM=offscreen ./build/tests/sol_mail_smoke scratch/sol_mail/smoke
```

요구사항: CMake 3.21+, C++20 컴파일러, Qt6(Core, Gui, Widgets, Network, Test),
SQLite3(FTS5 포함).

회사용/집용 옵션: `SOL_MAIL_BLOCK_REMOTE_LLM=ON`(기본, 로컬 LLM만) /
`OFF`(집에서 원격 OpenAI 호환 서버 허용).

## 실행 / CLI

```bash
sol-mail                         # GUI
sol-mail --version               # Sol Mail 1.0.0
sol-mail --self-test             # 기본값·DB 왕복 자가 점검
sol-mail --backup-now            # 헤드리스 증분 백업 (스케줄러용)
sol-mail --weekly-cleanup-scan   # 월요 정리 후보 스캔만 (삭제 없음)
sol-mail --apply-command "백업 새벽 2시로 바꿔 줘"
sol-mail --print-schedule        # schtasks 명령 + 다음 백업 시각
  [--data-dir DIR] [--eml-dir DIR] [--backup-dir DIR]
```

Windows 작업 스케줄러(`⚙ 백업 · 정리 → 작업 스케줄러 등록`):
- `SolMail\Backup` — 매일 00:00 (또는 설정한 주기·시각) `sol-mail.exe --backup-now`
- `SolMail\WeeklyScan` — 매주 월요일 06:00 `sol-mail.exe --weekly-cleanup-scan`

## 데이터 위치

- 설정: `QStandardPaths::AppDataLocation/settings.ini` (또는 `SOL_MAIL_DATA_DIR`)
- DB: 같은 폴더 `sol-mail.db` (WAL, FTS5)
- 첨부: `attachments/YYYY/MM/<sha16>_<이름>` (SHA-256 중복 제거)
- 자격 증명: Windows DPAPI 암호문(`credentials/*.dpapi`), Linux/테스트 메모리 전용
- 백업: 지정 폴더의 `mail/YYYY/MM/*.eml`, `attachments/YYYY/MM/`, `db/sol-mail-snapshot.sqlite`

## 정적 규칙 검사

```bash
python3 scripts/verify_code_rules.py   # 150줄/80칸/if 중첩 0/CMake 등록 PASS
```

## 테스트 구성 (ctest)

`sol_eml_tests`(.eml 파싱·RFC2047·인라인 cid·왕복),
`sol_store_tests`(SHA-256 중복 제거·FTS5 50ms 이내·보낸메일/받는사람 필터),
`sol_backup_tests`(증분 백업·꺼짐 보정·`--backup-now` 헤드리스·`--apply-command`),
`sol_cleanup_tests`(정리 후보 스캔·허락 시 압축/삭제·자동 삭제 0),
`sol_ai_tests`(분류 파서·타임아웃 폴백·취소 안전·AI 큐),
`sol_imap_tests`(인증 실패 1회 즉시 중단·재시도 0회·새 비밀번호 복구·28일 안내),
`sol_list_tests`(날짜별/AI 추천순 그룹·보기 모드 QSettings 저장),
`sol_schedule_tests`(일정 문장 파서·미실행 보정·schtasks 명령),
`sol_notify_tests`(🔴 중요만 알림·토스트 기본 OFF),
`sol_ui_tests`(다크 변환·이미지 차단·첨부 종류·설정 3탭·비밀번호 분리),
`sol_window_tests`(사이드바·필터·모드 저장·배지·정리 브리핑 승인 삭제).

스모크 캡처: `01_main_dark_preview.png`, `02_light_original_toggle.png`,
`03_settings_3tabs.png`, `04_date_group_mode.png` (Qt 경고 0줄 검증 포함).
