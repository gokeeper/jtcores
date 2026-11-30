/* SPDX-License-Identifier: GPL-3.0-or-later */

module jtcps1_hiscore(
    input             clk, rst, rom, frame, running, state_loaded,
    input             header, ioctl_ram, ioctl_wr,
    input      [26:0] ioctl_addr,
    input      [ 7:0] ioctl_dout,
    output            enabled,
    output reg [ 7:0] ioctl_din,
    output reg        upload_req,
    output            busreq,
    input             busack,
    output            ram_cs, ram_we,
    output     [15:1] ram_addr,
    output     [ 1:0] ram_dsn,
    output     [15:0] ram_din,
    input      [15:0] ram_data,
    input             ram_ok
);

localparam [26:0] PREFIX = 27'd128, PAYLOAD = PREFIX+27'd8;
reg [7:0] profile=8'hff;
reg [2:0] region_index;
wire [15:0] region_start;
wire [9:0] length, region_size;
wire [7:0] first_byte, last_byte;
wire region_store;
wire [26:0] end_addr = PAYLOAD+{17'd0,length};

assign enabled = length != 0;

jtcps1_hiscore_profiles u_profiles(
    .clk(clk), .profile(profile), .index(region_index), .length(length),
    .address(region_start), .size(region_size), .first_byte(first_byte),
    .last_byte(last_byte), .store(region_store)
);

// The first 128 bytes belong to the original EEPROM interface. The suffix
// is "HS", version, profile, length (big endian), CRC-16/CCITT, then RAM.
function [15:0] crc_byte(input [15:0] crc, input [7:0] value);
    integer bit_index;
    begin
        crc_byte = crc ^ {value,8'd0};
        for(bit_index=0; bit_index<8; bit_index=bit_index+1)
            crc_byte = (crc_byte << 1) ^ (crc_byte[15] ? 16'h1021 : 16'd0);
    end
endfunction

localparam [2:0] IDLE=0, ACQUIRE=1, REGION_GAP=2, REGION=3,
                 BYTE_GAP=4, READ=5, WRITE=6, FINISH=7;
reg [2:0] state;
reg [15:0] address;
reg [ 9:0] remaining, buffer_index;
reg [15:0] acquire_timer;
reg previous_frame, signature, initialized, restoring;
reg [15:0] sample_crc;
reg [15:0] previous_sample_crc;
reg previous_sample_valid;
reg [15:0] baseline_crc;
reg rebaseline;
reg published_bank, published_valid;
reg [15:0] published_crc;

reg [26:0] receive_next;
reg receive_valid;
reg [15:0] receive_crc, file_crc;
reg previous_ioctl_ram;

wire [26:0] file_offset = ioctl_addr-PAYLOAD;
wire receive = enabled && ioctl_ram && ioctl_wr && ioctl_addr>=PREFIX && ioctl_addr<end_addr;
wire receive_payload = receive && ioctl_addr>=PAYLOAD;
wire capture_byte = state==READ && ram_ok && region_store;
wire write_received = receive_payload && receive_valid && ioctl_addr==receive_next;
wire [7:0] ram_byte = address[0] ? ram_data[7:0] : ram_data[15:8];
wire [7:0] buffer_data = write_received ? ioctl_dout : ram_byte;
wire [9:0] buffer_addr = write_received ? file_offset[9:0] : buffer_index;
wire [7:0] buffer0, buffer1, upload0, upload1;
wire [7:0] upload_byte = published_bank ? upload1 : upload0;
wire [7:0] restore_byte = published_bank ? buffer1 : buffer0;
wire [15:0] new_receive_crc = crc_byte(receive_crc,ioctl_dout);
wire stable_sample = previous_sample_valid && previous_sample_crc==sample_crc;
wire signature_ok = (remaining!=region_size || ram_byte==first_byte) &&
                    (remaining!=1           || ram_byte==last_byte);

assign busreq = state!=IDLE;
assign ram_cs = state==READ || state==WRITE;
assign ram_we = state==WRITE;
assign ram_addr = address[15:1];
assign ram_dsn = address[0] ? 2'b10 : 2'b01;
assign ram_din = {restore_byte,restore_byte};

jtframe_dual_ram #(.DW(8),.AW(10)) u_buffer0(
    .clk0(clk), .addr0(buffer_addr), .data0(buffer_data), .q0(buffer0),
    .we0((write_received || capture_byte) && published_bank),
    .clk1(clk), .addr1(file_offset[9:0]), .data1(8'd0), .q1(upload0), .we1(1'b0)
);

jtframe_dual_ram #(.DW(8),.AW(10)) u_buffer1(
    .clk0(clk), .addr0(buffer_addr), .data0(buffer_data), .q0(buffer1),
    .we0((write_received || capture_byte) && !published_bank),
    .clk1(clk), .addr1(file_offset[9:0]), .data1(8'd0), .q1(upload1), .we1(1'b0)
);

always @* begin
    ioctl_din = 0;
    if(published_valid) case(ioctl_addr)
        PREFIX:       ioctl_din = "H";
        PREFIX+27'd1: ioctl_din = "S";
        PREFIX+27'd2: ioctl_din = 8'd1;
        PREFIX+27'd3: ioctl_din = profile;
        PREFIX+27'd4: ioctl_din = {6'd0,length[9:8]};
        PREFIX+27'd5: ioctl_din = length[7:0];
        PREFIX+27'd6: ioctl_din = published_crc[15:8];
        PREFIX+27'd7: ioctl_din = published_crc[7:0];
        default: if(ioctl_addr>=PAYLOAD && ioctl_addr<end_addr)
            ioctl_din = upload_byte;
    endcase
end

always @(posedge clk) begin
    if(header && ioctl_wr && ioctl_addr==63)
        profile <= ioctl_dout;

    previous_frame <= frame;
    previous_ioctl_ram <= ioctl_ram;
    upload_req <= 0;

    if(rom) begin
        published_bank <= 0;
        published_valid <= 0;
        published_crc <= 0;
        baseline_crc <= 0;
        receive_valid <= 0;
    end else if(receive) begin
        receive_next <= ioctl_addr+1'd1;
        if(ioctl_addr==PREFIX) begin
            receive_valid <= ioctl_dout=="H";
            receive_crc <= 16'hffff;
        end else if(ioctl_addr!=receive_next) begin
            receive_valid <= 0;
        end else case(ioctl_addr)
            PREFIX+27'd1: receive_valid <= receive_valid && ioctl_dout=="S";
            PREFIX+27'd2: receive_valid <= receive_valid && ioctl_dout==8'd1;
            PREFIX+27'd3: receive_valid <= receive_valid && ioctl_dout==profile;
            PREFIX+27'd4: receive_valid <= receive_valid && ioctl_dout=={6'd0,length[9:8]};
            PREFIX+27'd5: receive_valid <= receive_valid && ioctl_dout==length[7:0];
            PREFIX+27'd6: file_crc[15:8] <= ioctl_dout;
            PREFIX+27'd7: file_crc[ 7:0] <= ioctl_dout;
            default: begin
                receive_crc <= new_receive_crc;
                if(ioctl_addr==end_addr-1 && receive_valid && new_receive_crc==file_crc) begin
                    published_bank <= ~published_bank;
                    published_valid <= 1;
                    published_crc <= file_crc;
                    baseline_crc <= file_crc;
                end
            end
        endcase
    end else if(previous_ioctl_ram && !ioctl_ram) begin
        receive_valid <= 0;
    end else if(state==FINISH && !rst && !ioctl_ram && stable_sample &&
                (initialized || (signature && (!published_valid || rebaseline)))) begin
        if(rebaseline) baseline_crc <= sample_crc;
        if(!published_valid || (!rebaseline && sample_crc!=baseline_crc)) begin
            upload_req <= published_valid;
            published_bank <= ~published_bank;
            published_valid <= 1;
            published_crc <= sample_crc;
            baseline_crc <= sample_crc;
        end
    end

    if(rst || rom || !enabled) begin
        state <= IDLE;
        initialized <= 0;
        previous_sample_valid <= 0;
        rebaseline <= 0;
    end else case(state)
        IDLE: if(frame && !previous_frame && running && !ioctl_ram) begin
            acquire_timer <= 0;
            state <= ACQUIRE;
        end
        ACQUIRE: begin
            acquire_timer <= acquire_timer+1'd1;
            if(busack) begin
                region_index <= 0;
                buffer_index <= 0;
                signature <= 1;
                sample_crc <= 16'hffff;
                restoring <= 0;
                state <= REGION_GAP;
            end else if(&acquire_timer || ioctl_ram) state <= IDLE;
        end
        // The descriptor ROM updates one cycle after region_index changes.
        REGION_GAP: state <= REGION;
        REGION: begin
            if(region_size==0) begin
                state <= restoring ? IDLE : FINISH;
                if(restoring) initialized <= 1;
            end else if(restoring && !region_store) begin
                region_index <= region_index+1'd1;
                if(&region_index) begin
                    initialized <= 1;
                    state <= IDLE;
                end else state <= REGION_GAP;
            end else begin
                address <= region_start;
                remaining <= region_size;
                state <= BYTE_GAP;
            end
        end
        BYTE_GAP: state <= restoring ? WRITE : READ;
        READ, WRITE: if(ram_ok) begin
            if(!restoring) begin
                signature <= signature && signature_ok;
                if(region_store) sample_crc <= crc_byte(sample_crc,ram_byte);
            end
            if(region_store) buffer_index <= buffer_index+1'd1;
            if(remaining==1) begin
                region_index <= region_index+1'd1;
                if(&region_index) begin
                    state <= restoring ? IDLE : FINISH;
                    if(restoring) initialized <= 1;
                end else state <= REGION_GAP;
            end else begin
                address <= address+1'd1;
                remaining <= remaining-1'd1;
                state <= BYTE_GAP;
            end
        end
        FINISH: begin
            state <= IDLE;
            // A single capture can land between writes to a score entry.
            previous_sample_valid <= !ioctl_ram && (initialized || signature);
            previous_sample_crc <= sample_crc;
            if(!ioctl_ram && !initialized && signature && stable_sample) begin
                if(published_valid && !rebaseline) begin
                    previous_sample_valid <= 0;
                    region_index <= 0;
                    buffer_index <= 0;
                    restoring <= 1;
                    state <= REGION_GAP;
                end else initialized <= 1;
            end
            if(!ioctl_ram && stable_sample && (initialized || signature))
                rebaseline <= 0;
        end
        default: state <= IDLE;
    endcase

    // A full-state load rewinds RAM. Its table becomes the comparison
    // baseline without publishing it as a new persistent high score.
    if(state_loaded && enabled && !rst && !rom) begin
        previous_sample_valid <= 0;
        rebaseline <= 1;
    end
end

endmodule
