# Sol Mail — 초경량 로컬 AI 메일 비서

Windows 사내 PC용 **순수 C++20 / Qt6 Widgets + SQLite FTS5** 메일 읽기·분류·백업
전용 비서입니다. WebView2·브라우저 엔진 없이 HTML/표/인라인 이미지를 미리보고,
목록·열기·검색을 50ms 이내로 처리합니다. 발송 기능은 없습니다(메일을 더블클릭하면
Outlook처럼 별도 창에서 크게 읽습니다).

## 핵심 기능

- **초고속 로컬 캐시 + FTS5 검색**: SQLite FTS5(unicode61) 키워드 검색, `[보낸사람]`
  `[받는사람]` `[첨부]` 원클릭 필터 칩, LLM 미연결 시에도 100% 동작.
- **우측 미리보기**: QTextBrowser 기반 HTML/표/인라인(`cid:`) 이미지 렌더링,
  외부 추적 이미지는 기본 차단(`이미지 표시` 1클릭으로 허용).
- **다크 테마 기본 + `원본(흰색)` 1클릭 토글**: HTML 색·배경을 눈 편한 다크로
  자동 변환하고, 깨지는 표·뉴스레터만 원본 흰색으로 전환.
- **첨부파일 미리보기 — 본문 위쪽**: `.png/.jpg` 썸네일, `.txt/.log/.v/.md` 즉시 열람,
  `.pdf/.pptx/.xlsx` 원클릭 열기. 첨부 섹션은 `첨부 N`만 표시하고 본문 바로 위에 놓입니다.
  본문에 `cid:`로 이미 들어간 서명·명함·캡처 같은 인라인 이미지는 본문에서 그대로 보이고
  첨부 목록·`📎` 개수에는 포함되지 않습니다. 실제 파일 첨부(문서·압축·본문 미참조 이미지)만
  첨부로 셉니다.
- **3단 폴더 사이드바(접기/펼치기)**:
  - `서버 메일함`: 받은편지함 · 보낸편지함 · 지운편지함 · 기타 동기화 폴더(하위 트리)
  - `AI 분류`: 🔴 지금 볼 것 · 🟡 대기 중 · ⚪ 참고 · 공지 · 전체 백업 ·
    월요 정리 후보 (각 항목 건수 표시, 클릭 즉시 필터)
  - `PST 편지함`: `PST 불러오기`로 가져온 `.pst` 메일을 파일별·폴더별 트리로 표시
  - 패널 전체 접기/펼치기 버튼(`‹`/`›`)과 섹션 접기 지원, 패널 상태 QSettings 기억.
- **목록 보기 전환 `[날짜별] | [AI 추천순]`**:
  - 날짜별: 오늘 / 어제 / 이번 주 / 이전 섹션 헤더
  - AI 추천순: 🔴 지금 볼 것 → 🟡 대기 중 → ⚪ 참고 · 공지 → 분류 전
  - 마지막 선택 모드는 QSettings(`ui/listMode`)에 저장.
- **플러그형 `IMailSource`** (v1.3에서 IMAP 제거 → 2종):
  - `ClassicOutlookComSource` (Windows COM, Outlook 세션 재사용 — 비밀번호 저장 0)
  - `EmlFolderSource` (`.eml` 폴더: 루트=INBOX, `Sent/`=보낸편지함, `Deleted/`=지운편지함,
    기타 하위 폴더)
- **동기화 기본값**: 받은편지함 + 보낸편지함 + 지운편지함(+사용자 추가 폴더). 보낸 메일도
  백업과 FTS5 검색, `[받는사람]` 필터에 포함됩니다.
- **연결 확인 = 즉시 저장·동기화**: `계정 연결 테스트`가 `연결 OK`를 내면 설정을 바로 저장하고
  Outlook 동기화를 시작하며, 시작/진행/완료(N통)/0통/실패 메시지를 상단 상태 배지와 `계정`
  탭에 같이 표시합니다.
- **`PST 불러오기`**: 기존 `.pst` 파일 메일을 로컬 DB로 가져옵니다. 원본은 건드리지 않고
  임시 복사본만 Outlook에 연결해 읽으며(읽기 전용), 백그라운드·진행률·취소·중복 스킵을
  지원합니다. 가져온 메일은 사이드바 `PST 편지함`에 `PST/<파일명>/<폴더>`로 나타납니다.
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
- **비밀번호 월 1회 변경 대응**: Classic Outlook COM은 로그인 세션을 재사용하므로
  비밀번호 재입력이 필요 없습니다. IMAP 입력·비밀번호 배너는 v1.3에서 제거했고,
  LLM API 키만 설정 파일에 남기지 않고 Windows DPAPI(다른 OS는 메모리 전용)에 보관합니다.
- **`⚙` 설정 드로어(3탭)**: `메일 계정` / `AI (LLM)` / `백업 · 정리`.
  AI 탭에는 **테스트 채팅창**(대화 로그 + 한 줄 입력 + `보내기`/Enter, 응답 본문·지연 ms·
  실패 사유 표시)이 있어 연결을 눈으로 확인할 수 있습니다.
  비서 대화로 일정 변경: `sol-mail --apply-command "백업 새벽 2시로 바꿔 줘"`.
- **초간결 UI**: 상단 좌측에 앱 아이콘과 패널 토글(`‹`)만, 아담한 검색바·필터 칩·`⚙`·
  창 버튼. 사이드바·목록·본문 사이는 `QSplitter` 경계를 드래그해 폭을 조절하고(호버 시
  보라 강조, 폭은 QSettings 기억), 메일 본문과 더블클릭 창 모두 `Ctrl+휠` 확대/축소를
  지원합니다.
- **읽음/안 읽음 구분**: 읽은 메일 행은 제목·보낸사람·미리보기 색과 배경을 한 단계 낮춰
  어둡게 표시합니다(`mails.read_at`).
- **메일 목록 행**: 날짜와 시간을 함께(`12-31 13:07`) 표시하고, AI 분류 전 메일에는
  `분류 전` 배지를 붙이지 않습니다.

## v1.4 — 아웃룩과 같은 기본 조작감

- **다중 선택**: `Ctrl+클릭` 개별 추가/해제, `Shift+클릭` 범위 선택, `Ctrl+A` 목록 전체.
  여러 통이 선택되면 목록 상단이 `N통 선택됨`으로 바뀌고, 1통일 때는 기존처럼 미리보기가
  따라옵니다. 선택한 메일에 대한 삭제·읽음·복사는 모두 선택 전체에 적용됩니다.
- **삭제**: `Delete` = 지운편지함으로 이동, `Shift+Delete` = 확인 후 영구 삭제.
  이미 지운편지함 안이면 `Delete`도 확인 후 영구 삭제합니다.
  **삭제는 Sol Mail 로컬 DB 기준이며 Classic Outlook 원본 서버 메일은 건드리지 않습니다**
  (안내 문구에도 명시). 첨부 파일은 지우지 않고 정리 후보에서 다룹니다.
- **우클릭 메뉴**: `열기(별도 창)` · `읽음으로 표시` · `안 읽음으로 표시` ·
  `지운편지함으로 이동` · `영구 삭제` · `제목 복사` · `보낸사람 주소 복사`.
  여러 통을 선택해 두고 우클릭하면 선택 전체에 한꺼번에 적용됩니다.
- **키보드**: `↑`/`↓` 이동(미리보기 자동 갱신) · `Shift+↑/↓` 범위 선택 ·
  `Home`/`End`/`Page Up`/`Page Down`(+`Shift` 조합) · `Enter` 별도 창으로 열기 ·
  `Esc` 별도 창 닫기 · `Ctrl+Q` 읽음 / `Ctrl+U` 안 읽음 · `Ctrl+F` 검색 칸 ·
  `F5` 새로고침·동기화. 섹션 머리글은 건너뛰고 실제 메일만 선택합니다.
- **첨부 `전체 저장`**: 첨부 패널(미리보기·별도 창 모두)의 `첨부 N` 오른쪽 버튼으로
  이 메일의 실제 첨부를 Windows `다운로드` 폴더에 한꺼번에 저장합니다. 본문 인라인
  `cid:` 이미지는 제외하고, 같은 이름이 있으면 `파일명 (1).ext` 식으로 번호를 붙여
  덮어쓰지 않습니다. 저장 후 `N개 저장됨 · <폴더>` 알림과 `폴더 열기` 버튼이 나옵니다.

## 저장 데이터 보안 (평문 주의)

Sol Mail의 로컬 저장소는 **암호화되지 않은 평문**입니다.

- `sol-mail.db`(+ `-wal`): 메일 본문·제목·발신자, FTS5 검색 색인, 분류·백업 상태
- `attachments/YYYY/MM/`: 첨부 원본(압축 저장된 `.gz` 포함)
- 백업 폴더의 `mail/YYYY/MM/*.eml`, `attachments/`, `db/sol-mail-snapshot.sqlite`

따라서 **OS 전체 디스크 암호화(Windows BitLocker)가 필수**이며, 백업 폴더는
공유 폴더·클라우드 동기화 경로(OneDrive·네트워크 드라이브 등)를 **금지**합니다.
영구 삭제 시 `PRAGMA secure_delete=ON`으로 해제 페이지를 0으로 덮고 삭제 직후
`PRAGMA wal_checkpoint(TRUNCATE)`로 `-wal`에 남는 본문 조각도 비우지만, 물리
디스크·파일시스템 수준의 완전 삭제(SSD 셀 정리·TRIM·백업본 등)까지 보장하지는
않습니다. 향후 **SQLCipher(DB 암호화) + DPAPI(키
보관)** 도입을 검토 항목으로 남겨 둡니다.

## v1.5 보안 강화

- 외부 HTML 메일의 로컬 파일/UNC(`\\서버\공유`) 이미지 읽기 차단:
  `loadResource`는 거부 시 항상 1×1 투명 이미지(비이미지 리소스는 빈 값)를
  반환해 Qt의 파일 폴백을 없앴고, 필터도 `alt=">"`·`data-src`·
  `style="background-image:url(...)"` 우회를 막습니다.
- 첨부 OS 열기는 **확장자 허용 목록만** 사용(MIME 승격 금지). `url·chm·msc·scf·
  iso·img·vhd·lnk·ps1·hta·reg·msi·xll` 등과 매크로 문서(`docm/xlsm/pptm`)는 차단,
  `doc/docx/xls/xlsx/ppt/pptx/zip`은 열기 전 매크로·압축 경고 확인창을 띄웁니다.
- 첨부 표시·저장 파일명에서 양방향 제어문자(RLO 등) 제거, `이미지 표시`의
  사설망·루프백(127/8, 10/8, 172.16/12, 192.168/16, 169.254/16, ::1, fc00::/7,
  fe80::/10, localhost 및 그렇게 해석되는 호스트) 요청 차단.
- CI는 `SOL_MAIL_BLOCK_REMOTE_LLM=ON`을 명시적으로 고정합니다.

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
sol-mail --version               # Sol Mail 1.5.0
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
`sol_attach_tests`(인라인 cid: 이미지는 첨부 제외 · 실제 첨부 이미지 유지 · `📎` 개수),
`sol_security_tests`(로컬/UNC 이미지 차단 1×1 투명 대체 · 필터 우회 3종 · MIME 위조
첨부 차단·확인창 · 양방향 제어문자 제거 · `secure_delete` 잔존 검사 · 사설망 차단),
`sol_list_tests`(날짜별/AI 추천순 그룹·보기 모드 QSettings 저장),
`sol_schedule_tests`(일정 문장 파서·미실행 보정·schtasks 명령),
`sol_notify_tests`(🔴 중요만 알림·토스트 기본 OFF),
`sol_pst_import_tests`(PST 불러오기: 원본 무변경 복사·폴더/중복/취소·3단 오류·다이얼로그),
`sol_chat_tests`(AI 테스트 채팅: 응답·지연·HTTP 오류·빈 응답),
`sol_ui_tests`(다크 변환·이미지 차단·첨부 종류·설정 3탭·읽음 색·AI 채팅 신호),
`sol_p1_mail_tests`(첨부 정책·설정 키 분리·IMAP 설정 폴백·지운편지함 정책),
`sol_organize_tests`(지운편지함 이동·읽음 일괄 토글·영구 삭제·검색 반영,
`전체 저장` 중복 파일명 `파일명 (1).ext`·인라인 제외·압축 첨부 복원·경로 탈출 방지),
`sol_window_tests`(사이드바 3그룹·필터·모드 저장·배지·읽음 표시·더블클릭 창·분할 폭·
정리 브리핑 승인 삭제, v1.4 다중 선택·키보드·우클릭 메뉴·전체 저장).

스모크 캡처(오프스크린, Qt 경고 0줄 검증 포함): `01_main_dark_preview.png`,
`02_light_original_toggle.png`, `03_settings_3tabs.png`, `04_date_group_mode.png`,
`05_sidebar_3groups.png`, `06_attach_above_body.png`, `07_read_dim_rows.png`,
`08_mail_popup.png`, `09_account_no_imap.png`, `10_ai_test_chat.png`,
`11_pst_import_button.png`, `12_status_badge.png`,
v1.4: `13_multi_select.png`(N통 선택됨), `14_context_menu.png`(우클릭 메뉴),
`15_attach_save_all.png`(전체 저장 버튼), `16_attach_saved_notice.png`(저장 완료 알림),
`17_popup_save_all.png`(별도 창 전체 저장).
