#pragma once

static const char* kExcerpt =
    "### run1/vivado.rpt (errors: 2, lines: 812)\n"
    "418| INFO: [Synth 8-6157] synthesizing module 'cam_ctrl'\n"
    "419| ERROR: [Synth 8-439] module 'sync_ff' not found\n"
    "420| INFO: [Synth 8-6157] synthesizing module 'top'\n"
    "421| INFO: [Synth 8-6156] done\n"
    "775| INFO: [Timing 38-35] checking timing\n"
    "776| CRITICAL WARNING: [Timing 38-282] clock period too small\n"
    "777| INFO: [Timing 38-35] done\n"
    "### run2/sim.log (errors: 2, lines: 2040)\n"
    "1101| *E,UNDEF: sync_ff is not defined\n"
    "1102| Error-1234: elaboration failed\n";

static const char* kAnswer =
    "dont_touch 속성을 붙인 1-FF 지연 복제 블록이에요:\n"
    "```verilog\n"
    "`ifdef USE_FPGA\n"
    "  (* dont_touch = \"true\" *) reg rstn1, rstn2, rstn3, rstn4;\n"
    "  always @(posedge clk or negedge rstn) begin\n"
    "    if (!rstn) begin\n"
    "      rstn1 <= 1'b0; rstn2 <= 1'b0;\n"
    "      rstn3 <= 1'b0; rstn4 <= 1'b0;\n"
    "    end else begin\n"
    "      rstn1 <= 1'b1; rstn2 <= rstn1;\n"
    "    end\n"
    "  end\n"
    "`endif\n"
    "```\n"
    "// rstn3, rstn4도 같은 체인으로 이어 주면 됩니다.\n";
