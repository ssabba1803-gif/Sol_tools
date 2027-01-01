#!/usr/bin/env python3
"""Sol Mail 정적 코드 규칙 검사: 줄 수(150), 80칸, if 중첩, CMake 등록,
금지 토큰, 필수 산출물."""
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
MAX_LINES = 150
MAX_COLS = 80
SKIP_DIRS = {"build", "build-rel", "dist", ".git", "third_party"}
CODE_DIRS = ("src", "tests")
BANNED_TOKENS = (
    "QWebEngine", "QJSEngine", "QScriptEngine", "WebEngineView",
    "Qt6::WebEngine", "WebView2", "api.anthropic", "openai.com",
)
REQUIRED_TARGETS = (
    "sol_core", "sol_ui", "sol-mail", "sol_eml_tests", "sol_store_tests",
    "sol_backup_tests", "sol_cleanup_tests", "sol_ai_tests", "sol_attach_tests",
    "sol_list_tests", "sol_schedule_tests", "sol_notify_tests",
    "sol_ui_tests", "sol_window_tests", "sol_pst_import_tests",
    "sol_chat_tests", "sol_mail_smoke", "sol_imap_tests",
    "sol_naver_window_tests",
)
REQUIRED_FILES = (
    ".github/workflows/linux-tests.yml",
    ".github/workflows/windows-build.yml",
    "scripts/make_linux_portable.sh",
    "scripts/test_linux_portable.sh",
    "scripts/ci_windows_build.ps1",
    "resources/sol_mail_256.png",
    "resources/sol_mail.ico",
    "CMakeLists.txt",
    "tests/CMakeLists.txt",
    "README.md",
)


def rel(path):
    return os.path.relpath(path, ROOT).replace(os.sep, "/")


def walk_code():
    out = []
    for base in CODE_DIRS:
        root = os.path.join(ROOT, base)
        for dp, dn, fn in os.walk(root):
            dn[:] = sorted(d for d in dn if d not in SKIP_DIRS)
            for f in sorted(fn):
                if f.endswith((".h", ".hpp", ".cpp")):
                    out.append(os.path.join(dp, f))
    return out


def strip_comments_and_strings(text):
    out = []
    i = 0
    n = len(text)
    while i < n:
        if text.startswith("//", i):
            j = text.find("\n", i)
            i = n if j < 0 else j
            continue
        if text.startswith("/*", i):
            j = text.find("*/", i + 2)
            i = n if j < 0 else j + 2
            out.append(" ")
            continue
        c = text[i]
        if c == '"' or c == "'":
            q = c
            i += 1
            while i < n:
                if text[i] == "\\":
                    i += 2
                    continue
                if text[i] == q or text[i] == "\n":
                    i += 1
                    break
                i += 1
            out.append(" str ")
            continue
        out.append(c)
        i += 1
    return "".join(out)


def nested_if_hits(text):
    clean = strip_comments_and_strings(text)
    toks = re.findall(r"[A-Za-z_$][A-Za-z0-9_$]*|[{}();]", clean)
    stack = []
    pending = None
    prev = ""
    hits = 0
    for t in toks:
        if t == "if":
            if prev == "else":
                pending = None
            else:
                if pending == "if" or "if" in stack:
                    hits += 1
                pending = "if"
        elif t == "{":
            stack.append(pending if pending else "other")
            pending = None
        elif t == "}":
            if stack:
                stack.pop()
            pending = None
        elif t == ";":
            pending = None
        prev = t if t not in "{}();" else ""
    return hits


def cpp_files_in(path):
    text = open(path, encoding="utf-8").read()
    base = os.path.dirname(path)
    found = set()
    pat = re.compile(r'([A-Za-z0-9_./-]+\.(?:cpp|h|hpp))')
    for m in pat.finditer(text):
        tok = m.group(1)
        full = tok if "/" in tok else os.path.join(
            os.path.basename(base), tok) if base != ROOT else tok
        found.add(os.path.normpath(full).replace(os.sep, "/"))
    return found


def main():
    problems = []
    files = walk_code()
    over_lines = []
    over_cols = []
    if_hits = []
    for p in files:
        r = rel(p)
        text = open(p, encoding="utf-8").read()
        lines = text.split("\n")
        if lines and lines[-1] == "":
            lines = lines[:-1]
        if len(lines) > MAX_LINES:
            over_lines.append((r, len(lines)))
        for idx, line in enumerate(lines, 1):
            if len(line) > MAX_COLS:
                over_cols.append((r, idx, len(line)))
        if p.endswith((".cpp", ".h", ".hpp")):
            n = nested_if_hits(text)
            if n:
                if_hits.append((r, n))
        if p.endswith(".h") and "#pragma once" not in text:
            problems.append("missing #pragma once: %s" % r)

    registered = set()
    for cm in ("CMakeLists.txt", "tests/CMakeLists.txt"):
        registered |= cpp_files_in(os.path.join(ROOT, cm))
    unregistered = sorted(r for r in (rel(p) for p in files)
                          if r not in registered)
    missing_on_disk = sorted(x for x in registered
                             if not os.path.isfile(os.path.join(ROOT, x)))

    banned = []
    for p in files + [os.path.join(ROOT, "CMakeLists.txt"),
                      os.path.join(ROOT, "tests", "CMakeLists.txt")]:
        if not os.path.isfile(p):
            continue
        text = open(p, encoding="utf-8").read()
        for tok in BANNED_TOKENS:
            if tok in text:
                banned.append((rel(p), tok))

    cmake_all = ""
    for cm in ("CMakeLists.txt", "tests/CMakeLists.txt"):
        cmake_all += open(os.path.join(ROOT, cm), encoding="utf-8").read()
    targets = set(re.findall(
        r"(?:add_library|add_executable|qt_add_executable)\s*\(\s*"
        r"([A-Za-z_][\w-]*)", cmake_all))
    targets |= set(re.findall(r"sol_add_test\(\s*([A-Za-z_]\w*)",
                              cmake_all))
    missing_targets = [t for t in REQUIRED_TARGETS if t not in targets]

    missing_files = [f for f in REQUIRED_FILES
                     if not os.path.isfile(os.path.join(ROOT, f))]

    gi_ok = True
    gi = os.path.join(ROOT, ".gitignore")
    if not os.path.isfile(gi):
        gi_ok = False
    else:
        lines = [ln.strip() for ln in open(gi, encoding="utf-8")]
        if "/core" not in lines or "core.[0-9]*" not in lines:
            gi_ok = False
        if "core" in lines:
            gi_ok = False

    # Company-safe remote LLM block must stay ON by default and be pinned
    # explicitly in both CI workflows' configure steps.
    ci_pin = []
    cm_text = open(os.path.join(ROOT, "CMakeLists.txt"),
                   encoding="utf-8").read()
    if not re.search(
            r'option\(SOL_MAIL_BLOCK_REMOTE_LLM\s+"[^"]*"\s+ON\)',
            cm_text, re.S):
        ci_pin.append("CMakeLists.txt option default ON")
    ps1_text = open(os.path.join(ROOT, "scripts", "ci_windows_build.ps1"),
                    encoding="utf-8").read()
    if "-DSOL_MAIL_BLOCK_REMOTE_LLM=ON" not in ps1_text:
        ci_pin.append("ci_windows_build.ps1 pin")
    wf_text = open(os.path.join(ROOT, ".github", "workflows",
                                "linux-tests.yml"), encoding="utf-8").read()
    if "-DSOL_MAIL_BLOCK_REMOTE_LLM=ON" not in wf_text:
        ci_pin.append("linux-tests.yml pin")

    print("== 코드 파일 %d개 (.h/.cpp) ==" % len(files))
    print("  150줄 초과: %d %s" % (len(over_lines), over_lines[:12]))
    print("  80칸 초과: %d %s" % (len(over_cols), over_cols[:12]))
    print("  if 중첩 의심: %d %s" % (len(if_hits), if_hits[:12]))
    print("  CMake 미등록: %d %s" % (len(unregistered), unregistered[:12]))
    print("  CMake 누락 파일: %d %s" % (len(missing_on_disk),
                                        missing_on_disk[:12]))
    print("  금지 토큰: %d %s" % (len(banned), banned[:12]))
    print("  필수 타깃 누락: %d %s" % (len(missing_targets), missing_targets))
    print("  필수 파일 누락: %d %s" % (len(missing_files), missing_files))
    print("  .gitignore /core 규칙: %s" % ("OK" if gi_ok else "FAIL"))
    print("  CI 원격 LLM 차단 고정: %d %s" % (len(ci_pin), ci_pin))
    print("  규칙 문제: %d %s" % (len(problems), problems[:12]))

    ok = (not over_lines and not over_cols and not if_hits
          and not unregistered and not missing_on_disk and not banned
          and not missing_targets and not missing_files and gi_ok
          and not ci_pin and not problems)
    print("\n결과:", "PASS" if ok else "FAIL")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
