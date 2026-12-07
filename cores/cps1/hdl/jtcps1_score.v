/* SPDX-License-Identifier: GPL-3.0-or-later */

module jtcps1_score #(
    parameter [5:0] HEADER_ADDR = 6'd6
)(
    input         clk,
    input         rst,
    input         clk_cpu,
    input         header,
    input         ioctl_wr,
    input         ioctl_ram,
    input  [25:0] ioctl_addr,
    input  [ 7:0] ioctl_dout,
    input  [ 7:0] settings_dout,
    output [ 7:0] ioctl_din,
    output        settings_wr,

    input         prom_we,
    input  [15:0] prog_addr,
    input  [ 7:0] prog_data,
    output        firmware_we,

    input  [11:1] score_addr,
    output [15:0] score_data,
    output reg    score_present = 0,
    input  [ 2:0] serial,
`ifdef JTFRAME_MR_NVRAM_AUTOSAVE
    input         score_committed,
    output        nvram_upload_req,
`endif
    output        serial_out
);

reg  [15:0] score_start = 16'hffff;
wire [15:0] score_offset = prog_addr - {score_start[5:0],10'b0};
wire        score_we = prom_we && score_start!=16'hffff && score_offset[15:12]==0;
wire [ 1:0] score_lanes = score_we ? (score_offset[0] ? 2'b01 : 2'b10) : 2'b00;
wire [ 7:0] score_dout;
wire        settings_addr = ioctl_addr[25:7]==0;
wire        score_dump_addr = !settings_addr && ioctl_addr[25:11]==0;
wire        score_dump_wr = ioctl_wr && ioctl_ram && score_dump_addr;

assign settings_wr = ioctl_wr && ioctl_ram && settings_addr;
assign ioctl_din   = settings_addr ? settings_dout : score_dump_addr ? score_dout : 8'hff;
assign firmware_we = prom_we && !score_we;

`ifdef JTFRAME_MR_NVRAM_AUTOSAVE
// The ROM signals success after writing the CRC and commit marker.
jtframe_crossclk_strobe u_upload_req(
    .clk_in  ( clk_cpu          ),
    .clk_out ( clk              ),
    .stin    ( score_committed  ),
    .stout   ( nvram_upload_req )
);
`endif

// Header and PROM use the download clock. Score code remains available across
// game resets, and each new ROM download has to load its own complete PROM.
always @(posedge clk) begin
    if( header && ioctl_wr ) begin
        case( ioctl_addr[5:0] )
            6'd0:             begin score_present <= 0; score_start <= 16'hffff; end
            HEADER_ADDR:      score_start[7:0] <= ioctl_dout;
            HEADER_ADDR+6'd1: score_start[15:8] <= ioctl_dout;
            default: ;
        endcase
    end else if( score_we && (&score_offset[11:0]) ) begin
        score_present <= 1;
    end
end

jtframe_dual_ram16 #(.AW(11)) u_code(
    .clk0  ( clk                ),
    .addr0 ( score_offset[11:1] ),
    .data0 ( {2{prog_data}}      ),
    .we0   ( score_lanes        ),
    .q0    (                    ),
    .clk1  ( clk_cpu            ),
    .addr1 ( score_addr         ),
    .data1 ( 16'd0              ),
    .we1   ( 2'b00              ),
    .q1    ( score_data         )
);

// The existing settings chip keeps its original width, including the CPS1.5
// x8 protocol. The patched program uses a separate x16 chip for the extension.
// Defaults and saved NVRAM can arrive before the ROM selects the score PROM.
jt9346_16b8b_configurable #(.AW(10),.CW_SHORT(6),.DW(16)) u_score_eeprom(
`ifdef CPS1_SAVESTATE
    .ss_req     ( 1'b0                 ),
    .ss_wr      ( 1'b0                 ),
    .ss_hold    ( 1'b0                 ),
    .ss_regs_wr ( 1'b0                 ),
    .ss_addr    ( 10'd0                ),
    .ss_din     ( 16'd0                ),
    .ss_dout    (                      ),
    .ss_regs_dout(                     ),
`endif
    .rst        ( rst                  ),
    .clk        ( clk                  ),
    .sclk       ( serial[1]            ),
    .sdi        ( serial[0]            ),
    .sdo        ( serial_out           ),
    .scs        ( serial[2]            ),
    .short_cmd  ( 1'b0                 ),
    .dump_clk   ( clk                  ),
    .dump_addr  ( {1'b0,ioctl_addr[10:0]} ),
    .dump_we    ( score_dump_wr        ),
    .dump_din   ( ioctl_dout           ),
    .dump_dout  ( score_dout           ),
    .dump_flag  (                      ),
    .dump_clr   ( ioctl_ram            )
);

endmodule
