`timescale 1ns / 1ps

module test;
`ifdef CPS15
localparam [5:0] HEADER_ADDR = 8;
`else
localparam [5:0] HEADER_ADDR = 6;
`endif

reg clk=0, clk_cpu=0;
reg rst=1, header=0, ioctl_wr=0, ioctl_ram=0, prom_we=0;
reg [25:0] ioctl_addr=0;
reg [ 7:0] ioctl_dout=0, prog_data=0;
reg [15:0] prog_addr=0;
reg [11:1] score_addr=0;
reg [ 2:0] serial=0;
wire [7:0] ioctl_din;
wire [15:0] score_data;
wire settings_wr, firmware_we, score_present, serial_out;

always #5 clk = ~clk;
always #10 clk_cpu = ~clk_cpu;

jtcps1_score #(.HEADER_ADDR(HEADER_ADDR)) uut(
    .clk(clk), .rst(rst), .clk_cpu(clk_cpu), .header(header),
    .ioctl_wr(ioctl_wr), .ioctl_ram(ioctl_ram), .ioctl_addr(ioctl_addr),
    .ioctl_dout(ioctl_dout), .settings_dout(8'ha5),
    .ioctl_din(ioctl_din), .settings_wr(settings_wr),
    .prom_we(prom_we), .prog_addr(prog_addr), .prog_data(prog_data),
    .firmware_we(firmware_we), .score_addr(score_addr), .score_data(score_data),
    .score_present(score_present), .serial(serial), .serial_out(serial_out)
);

task host_byte(input [25:0] address, input [7:0] value, input settings);
    begin
        ioctl_addr=address; ioctl_dout=value; ioctl_wr=1;
        @(negedge clk);
        if(settings_wr!==settings) $fatal(1,"Incorrect settings write select at %h", address);
        ioctl_wr=0;
        @(negedge clk);
    end
endtask

task prom_byte(input [15:0] address, input [7:0] value, input firmware);
    begin
        prog_addr=address; prog_data=value; prom_we=1;
        @(negedge clk);
        if(firmware_we!==firmware) $fatal(1,"Incorrect firmware write select at %h", address);
        prom_we=0;
    end
endtask

task serial_bit(input value);
    begin
        serial={1'b1,1'b0,value};
        repeat(3) @(negedge clk);
        serial[1]=1;
        repeat(3) @(negedge clk);
    end
endtask

integer k;
reg [15:0] word_read;
localparam [12:0] READ_SCORE = 13'h1840;

initial begin
    repeat(4) @(negedge clk);
    ioctl_ram=1;
    host_byte(26'd127,8'ha5,1);
    if(ioctl_din!==8'ha5) $fatal(1,"Settings read was not selected");
    host_byte(26'd128,8'h34,0);
    host_byte(26'd129,8'h12,0);
    ioctl_ram=0;
    rst=0;
    serial_bit(0);
    for(k=12;k>=0;k=k-1) serial_bit(READ_SCORE[k]);
    for(k=15;k>=0;k=k-1) begin
        serial_bit(0);
        word_read[k]=serial_out;
    end
    if(word_read!==16'h1234) $fatal(1,"Score EEPROM word was %h",word_read);
    serial=0;

    header=1;
    host_byte(0,0,0);
    host_byte({20'd0,HEADER_ADDR},8'h3f,0);
    host_byte({20'd0,HEADER_ADDR}+26'd1,8'h01,0);
    header=0;
    prom_byte(16'hfbff,8'hee,1);
    prom_byte(16'hfc00,8'h4e,0);
    prom_byte(16'hfc01,8'h75,0);
    if(score_present) $fatal(1,"Partial score PROM enabled");
    for(k=2;k<4096;k=k+1)
        prom_byte(16'hfc00+16'(k),8'hff,0);
    repeat(3) @(negedge clk_cpu);
    if(!score_present || score_data!==16'h4e75) $fatal(1,"Wrong score PROM word or enable");

    rst=1;
    repeat(3) @(negedge clk);
    if(!score_present) $fatal(1,"Game reset disabled loaded score PROM");
    header=1;
    host_byte(0,0,0);
    host_byte({20'd0,HEADER_ADDR},8'hff,0);
    host_byte({20'd0,HEADER_ADDR}+26'd1,8'hff,0);
    header=0;
    prom_byte(16'hfc00,8'hff,1);
    if(score_present) $fatal(1,"Stock header kept the previous score PROM enabled");
    $display("PASS");
    $finish;
end
endmodule
