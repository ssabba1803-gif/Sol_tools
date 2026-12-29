# Sol Editor — 샘플 문서

**Sol Editor**는 Verilog · SystemVerilog · Makefile · Markdown를 한 창에서 보는
초경량 네이티브 에디터입니다.

## 주요 기능

- VS Code Dark+ 스타일 구문 강조 (`QSyntaxHighlighter`, 순수 C++)
- 멀티 탭 + 왼쪽 폴더 트리 (`*.v`, `*.sv`, `Makefile`, `*.md`)
- 줄 번호 거터, 홀/짝 줄 배경, 현재 줄 강조
- `Ctrl+F` 찾기, `Ctrl+H` 바꾸기, `Ctrl+G` 줄 이동
- `Ctrl+X` / `Ctrl+C` (선택 없이) → 현재 줄 잘라내기 / 복사
- `Ctrl+휠` 확대·축소, `Ctrl+0` 초기화

## 신호 강조

1. 신호를 **더블클릭**하면 파일 안의 같은 식별자가 모두 *임시 강조* 됩니다.
2. **우클릭 → 색상 강조 고정**으로 6색 중 하나를 고르면
   *고정 네모 박스*가 유지됩니다 (노랑 · 하늘 · 연두 · 분홍 · 보라 · 주황).
3. **모든 강조 해제**로 한 번에 지울 수 있습니다.

> 팁: 여러 신호에 서로 다른 색을 동시에 고정해 두면
> `clk`, `rst_n`, `valid`, `data_q`의 흐름을 한눈에 추적할 수 있습니다.

## 코드 예시

```verilog
always_ff @(posedge clk or negedge rst_n) begin
    if (!rst_n) count_q <= '0;
    else if (valid) count_q <= count_q + 1'b1;
end
```

인라인 코드 `assign ready = ~full;` 도 강조됩니다.

- [Verilog 스펙](https://en.wikipedia.org/wiki/Verilog)
- [저장소 이슈](https://github.com/ssabba1803-gif/rtl-editor/issues)

*초경량*, ~~느린 에디터~~ 없이 빠르게 동작합니다.
