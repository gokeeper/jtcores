/* SPDX-License-Identifier: GPL-3.0-or-later */

module hiscore_case #(parameter PROFILE=1)(output reg done=0);
localparam CAPTCOMM=PROFILE==1, WOF=PROFILE==2, FINAL_FIGHT=PROFILE==13;
localparam LENGTH=CAPTCOMM ? 404 : WOF ? 134 : FINAL_FIGHT ? 63 : 306;
localparam [15:1] FIRST = CAPTCOMM ? 15'h0000 : WOF ? 15'h31b4 :
                         FINAL_FIGHT ? 15'h4286 : 15'h25d4;
localparam [15:1] SCORE = FIRST+15'd1;

reg clk=0;
always #5 clk=~clk;
reg rst=1, rom=0, frame=0, running=1;
reg state_loaded=0;
reg header=0, ioctl_ram=0, ioctl_wr=0;
reg [26:0] ioctl_addr=0;
reg [7:0] ioctl_dout=0;
wire enabled, upload_req, busreq, ram_cs, ram_we;
wire [7:0] ioctl_din;
wire [7:0] eeprom_dout;
wire [15:1] ram_addr;
wire [1:0] ram_dsn;
wire [15:0] ram_din;
reg [15:0] ram_data=0;
reg busack=0, ram_ok=0;
reg ram_pending=0;
reg [15:0] memory[0:32767];
reg [7:0] file_image[128:135+LENGTH];
integer writes=0, uploads=0;

jtcps1_hiscore dut(.*);

// The top level selects the original EEPROM for the first 128 bytes.
jt9346_16b8b #(.DW(8),.AW(7)) eeprom(
    .rst(rst), .clk(clk), .sclk(1'b0), .sdi(1'b0), .scs(1'b0), .sdo(),
    .dump_clk(clk), .dump_addr(ioctl_addr[7:0]),
    .dump_we(ioctl_ram && ioctl_wr && ioctl_addr<128),
    .dump_din(ioctl_dout), .dump_dout(eeprom_dout), .dump_flag(),
    .dump_clr(ioctl_ram)
);

always @(posedge clk) begin
    busack <= busreq;
    if(rst || !ram_cs) begin
        ram_pending <= 0;
        ram_ok <= 0;
    end else if(!ram_pending) begin
        if(!busack) $fatal(1,"Access without CPU grant");
        ram_pending <= 1;
        ram_data <= memory[ram_addr];
        ram_ok <= 1;
        if(ram_we) begin
            if(!ram_dsn[1]) memory[ram_addr][15:8] <= ram_din[15:8];
            if(!ram_dsn[0]) memory[ram_addr][ 7:0] <= ram_din[ 7:0];
            writes <= writes+1;
        end
    end
    if(upload_req) uploads <= uploads+1;
end

task tick;
    @(negedge clk);
endtask

task boot(input [7:0] profile);
    rst=1;
    rom=1;
    tick();
    header=1;
    ioctl_wr=1;
    ioctl_addr=63;
    ioctl_dout=profile;
    tick();
    header=0;
    ioctl_wr=0;
    rom=0;
    tick();
endtask

task initialize_game;
    if(CAPTCOMM) begin
        memory[15'h0000]=16'h0800;
        memory[15'h00c6]=16'h0001;
    end else if(WOF) begin
        memory[FIRST]=0;
        memory[15'h3bec]=16'hff00;
        memory[15'h3c27]=16'h0010;
    end else if(FINAL_FIGHT) begin
        memory[FIRST]=16'hff00;
        memory[15'h42a3]=16'h5000;
    end else begin
        memory[FIRST]=0;
        memory[15'h25de]=16'h0100;
        memory[15'h25e8]=16'h0100;
        memory[15'h25f2]=16'h0100;
        memory[15'h266b]=16'hff00;
        memory[15'h266c]=16'h0034;
    end
endtask

task sample_frame;
    frame=1;
    tick();
    frame=0;
    tick();
    while(busreq) tick();
    repeat(3) tick();
endtask

task write_file(input integer start, input integer limit);
    ioctl_ram=1;
    for(integer addr=start; addr<limit; addr=addr+1) begin
        ioctl_addr=addr;
        ioctl_dout=addr<128 ? 8'(addr ^ 'h5a) : file_image[addr];
        ioctl_wr=1;
        tick();
    end
    ioctl_ram=0;
    ioctl_wr=0;
    tick();
endtask

initial begin
    for(integer addr=0; addr<32768; addr=addr+1) memory[addr]=0;
    tick();
    boot(8'hff);
    rst=0;
    initialize_game();
    sample_frame();
    if(enabled || uploads || writes) $fatal(1,"Other sets must never activate high-score saving");

    boot(PROFILE);
    if(!enabled) $fatal(1,"Profile selector was ignored");
    // Main_MiSTer pads a legacy 128-byte file to the MRA's transfer size.
    for(integer addr=128; addr<136+LENGTH; addr=addr+1) file_image[addr]=0;
    write_file(0,136+LENGTH);
    rst=0;
    ioctl_ram=1;
    for(integer addr=0; addr<128; addr=addr+1) begin
        ioctl_addr=addr;
        tick();
        if(eeprom_dout!=8'(addr ^ 'h5a)) $fatal(1,"Legacy EEPROM byte was lost");
    end
    ioctl_ram=0;
    tick();
    memory[FIRST]=16'h1234;
    sample_frame();
    sample_frame();
    ioctl_addr=128;
    tick();
    if(ioctl_din || uploads || writes) $fatal(1,"Uninitialized or legacy data was treated as scores");
    initialize_game();
    sample_frame();
    sample_frame();
    if(ioctl_din!="H" || uploads || writes) $fatal(1,"First capture must establish a clean baseline");

    memory[SCORE]=16'h1234;
    sample_frame();
    if(uploads) $fatal(1,"An unstable capture was published");
    sample_frame();
    sample_frame();
    if(uploads!=1) $fatal(1,"Changed scores must request exactly one upload");
    ioctl_ram=1;
    for(integer addr=128; addr<136+LENGTH; addr=addr+1) begin
        ioctl_addr=addr;
        tick();
        file_image[addr]=ioctl_din;
    end
    memory[SCORE]=16'h5678;
    sample_frame();
    ioctl_addr=138;
    tick();
    if(ioctl_din!=8'h12 || uploads!=1) $fatal(1,"Snapshot changed during upload");
    ioctl_ram=0;
    tick();
    sample_frame();
    sample_frame();
    if(uploads!=2) $fatal(1,"Changes after upload must request another save");

    boot(PROFILE);
    memory[SCORE]=0;
    if(FINAL_FIGHT) memory[15'h42a3][7:0]=8'h47;
    write_file(0,136+LENGTH);
    rst=0;
    sample_frame();
    sample_frame();
    if(memory[SCORE]!=16'h1234 || writes!=LENGTH || uploads!=2)
        $fatal(1,"Valid file did not restore exactly once");
    if(FINAL_FIGHT && memory[15'h42a3][7:0]!=8'h47)
        $fatal(1,"Odd-sized range overwrote neighboring RAM");
    sample_frame();
    sample_frame();
    if(writes!=LENGTH || uploads!=2) $fatal(1,"Restore repeated or marked scores dirty");

    // A full save-state load can rewind the score table without saving it.
    memory[SCORE]=16'h4321;
    state_loaded=1;
    tick();
    state_loaded=0;
    sample_frame();
    sample_frame();
    ioctl_addr=138;
    tick();
    if(ioctl_din!=8'h12 || uploads!=2) $fatal(1,"State restore overwrote persistent scores");
    memory[SCORE]=16'h8765;
    sample_frame();
    sample_frame();
    if(uploads!=3) $fatal(1,"A score after a state restore was not saved");

    boot(PROFILE);
    memory[SCORE]=0;
    file_image[138]=8'hff;
    write_file(0,136+LENGTH);
    rst=0;
    sample_frame();
    sample_frame();
    if(memory[SCORE] || writes!=LENGTH) $fatal(1,"Bad CRC restored a score");

    boot(PROFILE);
    file_image[138]=8'h12;
    file_image[131]=8'hff;
    write_file(0,136+LENGTH);
    rst=0;
    sample_frame();
    sample_frame();
    if(memory[SCORE] || writes!=LENGTH) $fatal(1,"Another set restored a score");

    boot(PROFILE);
    file_image[131]=PROFILE;
    write_file(0,134+LENGTH);
    rst=0;
    sample_frame();
    sample_frame();
    if(memory[SCORE] || writes!=LENGTH) $fatal(1,"Truncated data restored a score");
    done=1;
end
endmodule

module test;
wire captcomm_done, wof_done, ffight_done, qadjr_done;
hiscore_case #(.PROFILE(1)) captcomm(captcomm_done);
hiscore_case #(.PROFILE(2)) wof(wof_done);
hiscore_case #(.PROFILE(13)) ffight(ffight_done);
hiscore_case #(.PROFILE(34)) qadjr(qadjr_done);

initial begin
    wait(captcomm_done && wof_done && ffight_done && qadjr_done);
    $display("PASS");
    $finish;
end

initial begin
    #2000000;
    $fatal(1,"High-score test timed out");
end
endmodule
