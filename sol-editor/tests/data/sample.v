// ============================================================================
//  sample.v — Sol Editor syntax highlight sample
//  Tiny AXI-stream style counter / checker used for screenshots and tests
// ============================================================================
`timescale 1ns / 1ps
`default_nettype none

`define WIDTH 32
`define DEPTH (1 << 4)

package rtl_pkg;
    typedef enum logic [1:0] {
        ST_IDLE  = 2'd0,
        ST_LOAD  = 2'd1,
        ST_RUN   = 2'd2,
        ST_DONE  = 2'd3
    } state_t;

    typedef struct packed {
        logic [31:0] data;
        logic        last;
    } beat_t;
endpackage : rtl_pkg

/* ----------------------------------------------------------------------------
 *  Streaming counter
 *  - counts valid beats while enabled
 *  - raises done when count reaches THRESHOLD
 * ------------------------------------------------------------------------- */
module stream_counter #(
    parameter int unsigned WIDTH     = `WIDTH,
    parameter int unsigned THRESHOLD = 16
) (
    input  logic             clk,
    input  logic             rst_n,
    input  logic             enable,
    input  logic             valid,
    output logic             ready,
    output logic [WIDTH-1:0] count,
    output logic [WIDTH-1:0] data_q,
    output logic             done
);

    import rtl_pkg::*;

    localparam int unsigned HALF = THRESHOLD / 2;
    localparam logic [WIDTH-1:0] MAX_VAL = {WIDTH{1'b1}};

    state_t state;
    logic [WIDTH-1:0] count_q;
    logic [7:0] checksum;

    assign ready = (state != ST_DONE);
    assign data_q = count_q;
    assign done = (state == ST_DONE);

    always_comb begin
        unique case (state)
            ST_IDLE: checksum = 8'h00;
            ST_LOAD: checksum = 8'hA5;
            ST_RUN:  checksum = count_q[7:0] ^ 8'hFF;
            default: checksum = 8'hFF;
        endcase
    end

    always_ff @(posedge clk or negedge rst_n) begin
        if (!rst_n) begin
            state   <= ST_IDLE;
            count_q <= '0;
        end else if (enable) begin
            case (state)
                ST_IDLE: begin
                    state   <= ST_LOAD;
                    count_q <= 32'd0;
                end
                ST_LOAD: begin
                    state <= ST_RUN;
                    $display("stream_counter: start, threshold=%0d", THRESHOLD);
                end
                ST_RUN: begin
                    if (valid) begin
                        count_q <= count_q + 32'd1;
                    end
                    if (count_q >= THRESHOLD) begin
                        state <= ST_DONE;
                    end
                end
                ST_DONE: begin
                    state <= ST_IDLE;
                end
                default: state <= ST_IDLE;
            endcase
        end
    end

    assign count = count_q;

endmodule : stream_counter

module stream_tb_lite (
    input  logic clk,
    input  logic rst_n,
    input  logic valid,
    output logic ready,
    output logic [31:0] count,
    output logic [31:0] data_q,
    output logic done
);
    logic enable;
    logic [3:0] beat;

    assign enable = 1'b1;

    stream_counter #(
        .WIDTH     (32),
        .THRESHOLD (8)
    ) u_counter (
        .clk    (clk),
        .rst_n  (rst_n),
        .enable (enable),
        .valid  (valid),
        .ready  (ready),
        .count  (count),
        .data_q (data_q),
        .done   (done)
    );

    always_ff @(posedge clk) begin
        beat <= valid ? beat + 4'd1 : beat;
    end
endmodule
