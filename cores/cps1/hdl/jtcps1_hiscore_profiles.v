/* SPDX-License-Identifier: GPL-3.0-or-later */

// Per-set work RAM ranges from the MAME high-score database at
// https://github.com/mamedev/mame/blob/283641602df2e427df61583083b317f96ba79a5b/plugins/hiscore/hiscore.dat
// Profile IDs 1 and 2 retain the pilot releases' NVRAM format. Keep these IDs
// and the matching MRA header bytes stable when adding new profiles.
module jtcps1_hiscore_profiles(
    input             clk,
    input      [ 7:0] profile,
    input      [ 2:0] index,
    output reg [ 9:0] length,
    output     [15:0] address,
    output     [ 9:0] size,
    output     [ 7:0] first_byte, last_byte,
    output            store
);

reg [42:0] ranges [0:511];
reg [42:0] descriptor;
integer row;
initial begin
    for(row=0; row<512; row=row+1) ranges[row]=0;
    // captcomm, captcommj, captcommjr1, captcommr1, captcommu
    ranges[  8] = {16'h0000, 10'd400, 8'h08, 8'h00, 1'b1};
    ranges[  9] = {16'h018d, 10'd1, 8'h01, 8'h01, 1'b0};
    ranges[ 10] = {16'ha8c2, 10'd4, 8'h00, 8'h00, 1'b1};
    // wof, wofa, wofj, wofr1, wofu
    ranges[ 16] = {16'h6368, 10'd10, 8'h00, 8'h00, 1'b1};
    ranges[ 17] = {16'h77d8, 10'd120, 8'hff, 8'h10, 1'b1};
    ranges[ 18] = {16'h63d4, 10'd4, 8'h00, 8'h00, 1'b1};
    // 1941, 1941j, 1941r1, 1941u
    ranges[ 24] = {16'h9680, 10'd120, 8'hff, 8'h00, 1'b1};
    ranges[ 25] = {16'h0d98, 10'd4, 8'h00, 8'h00, 1'b1};
    // 3wonders, 3wondersh, 3wondersr1, wonder3
    ranges[ 32] = {16'hd0ce, 10'd20, 8'hff, 8'h36, 1'b1};
    ranges[ 33] = {16'hd0f6, 10'd80, 8'h00, 8'h00, 1'b1};
    ranges[ 34] = {16'hd196, 10'd40, 8'hff, 8'h06, 1'b1};
    ranges[ 35] = {16'hd1be, 10'd80, 8'h00, 8'h00, 1'b1};
    ranges[ 36] = {16'hd25e, 10'd40, 8'hff, 8'hce, 1'b1};
    ranges[ 37] = {16'hd286, 10'd80, 8'h00, 8'h00, 1'b1};
    ranges[ 38] = {16'h0dae, 10'd12, 8'h00, 8'h00, 1'b1};
    // area88, area88r, unsquad
    ranges[ 40] = {16'h101c, 10'd80, 8'h00, 8'h26, 1'b1};
    ranges[ 41] = {16'h107c, 10'd8, 8'h00, 8'h00, 1'b1};
    // cawing, cawingj, cawingr1, cawingu, cawingur1
    ranges[ 48] = {16'hd9b4, 10'd40, 8'h00, 8'h00, 1'b1};
    ranges[ 49] = {16'hda04, 10'd20, 8'hff, 8'hd4, 1'b1};
    ranges[ 50] = {16'hda2c, 10'd4, 8'h00, 8'h00, 1'b1};
    // chikij, mtwins
    ranges[ 56] = {16'h12c8, 10'd400, 8'h00, 8'h00, 1'b1};
    ranges[ 57] = {16'h9168, 10'd40, 8'h02, 8'h5b, 1'b1};
    ranges[ 58] = {16'he006, 10'd4, 8'h00, 8'h00, 1'b1};
    // cworld2j
    ranges[ 64] = {16'h0f68, 10'd4, 8'h00, 8'h01, 1'b1};
    ranges[ 65] = {16'h0f6c, 10'd156, 8'h00, 8'h00, 1'b1};
    // daimakai, daimakair, ghouls, ghoulsu
    ranges[ 72] = {16'hbf4c, 10'd120, 8'h48, 8'ha8, 1'b1};
    ranges[ 73] = {16'h087a, 10'd4, 8'h00, 8'h00, 1'b1};
    ranges[ 74] = {16'hbfa9, 10'd1, 8'h01, 8'h01, 1'b0};
    // dino, dinoa, dinoj, dinou
    ranges[ 80] = {16'hf03e, 10'd784, 8'h00, 8'h00, 1'b1};
    ranges[ 81] = {16'hf34e, 10'd16, 8'h99, 8'h00, 1'b1};
    // dynwar, dynwara, dynwarj, dynwarjr
    ranges[ 88] = {16'he2d6, 10'd60, 8'he2, 8'h00, 1'b1};
    ranges[ 89] = {16'h8158, 10'd4, 8'h00, 8'h00, 1'b1};
    // ffight, ffightj
    ranges[ 96] = {16'h850c, 10'd60, 8'hff, 8'h00, 1'b1};
    ranges[ 97] = {16'h80a0, 10'd4, 8'h00, 8'h00, 1'b1};
    // ffighta, ffightu1
    ranges[104] = {16'h850c, 10'd59, 8'hff, 8'h50, 1'b1};
    ranges[105] = {16'h80a0, 10'd4, 8'h00, 8'h00, 1'b1};
    // ffightj1, ffightua
    ranges[112] = {16'h850e, 10'd57, 8'h85, 8'h50, 1'b1};
    ranges[113] = {16'h80a0, 10'd4, 8'h00, 8'h01, 1'b1};
    // ffightj2
    ranges[120] = {16'h850e, 10'd57, 8'h85, 8'h50, 1'b1};
    ranges[121] = {16'h80a0, 10'd4, 8'h00, 8'h02, 1'b1};
    // ffightj3
    ranges[128] = {16'h850c, 10'd60, 8'hff, 8'h00, 1'b1};
    ranges[129] = {16'h80a0, 10'd4, 8'h00, 8'h03, 1'b1};
    // ffightj4, ffightub, ffightuc
    ranges[136] = {16'h850e, 10'd57, 8'h85, 8'h50, 1'b1};
    ranges[137] = {16'h80a0, 10'd4, 8'h00, 8'h03, 1'b1};
    // ffightu
    ranges[144] = {16'h850e, 10'd57, 8'h85, 8'h50, 1'b1};
    ranges[145] = {16'h80a0, 10'd4, 8'h00, 8'h00, 1'b1};
    // forgottn, forgottnj, forgottnu, forgottnua, forgottnuaa, forgottnuc, forgottnue, lostwrld, lostwrldo
    ranges[152] = {16'he142, 10'd80, 8'h00, 8'h20, 1'b1};
    ranges[153] = {16'hb2a0, 10'd4, 8'h00, 8'h00, 1'b1};
    // gulunpa
    ranges[160] = {16'h85eb, 10'd170, 8'h00, 8'h01, 1'b1};
    ranges[161] = {16'hc763, 10'd3, 8'h00, 8'h88, 1'b1};
    // knights, knightsj, knightsja, knightsu
    ranges[168] = {16'he53a, 10'd599, 8'h00, 8'h00, 1'b1};
    ranges[169] = {16'he78f, 10'd1, 8'h05, 8'h05, 1'b0};
    ranges[170] = {16'he7ca, 10'd1, 8'h02, 8'h02, 1'b1};
    ranges[171] = {16'ha4b6, 10'd4, 8'h00, 8'h00, 1'b1};
    // kod, kodr1
    ranges[176] = {16'h9d94, 10'd40, 8'h01, 8'h04, 1'b1};
    // kodj, kodja, kodr2, kodu
    ranges[184] = {16'h9d94, 10'd40, 8'h00, 8'h04, 1'b1};
    // mbomberj, slammast, slammastu
    ranges[192] = {16'ha138, 10'd2, 8'h00, 8'h10, 1'b1};
    ranges[193] = {16'ha13a, 10'd174, 8'h00, 8'h00, 1'b1};
    // mbombrd, mbombrdj
    ranges[200] = {16'ha0cc, 10'd2, 8'h00, 8'h10, 1'b1};
    ranges[201] = {16'ha0ce, 10'd174, 8'h00, 8'h00, 1'b1};
    // megaman, megamana, rockmanj
    ranges[208] = {16'heed0, 10'd40, 8'h00, 8'h00, 1'b1};
    ranges[209] = {16'hef10, 10'd40, 8'h00, 8'h02, 1'b1};
    // mercs, mercsj, mercsu, mercsur1
    ranges[216] = {16'h0fd0, 10'd160, 8'h00, 8'h20, 1'b1};
    // msword, mswordj, mswordr1, mswordu
    ranges[224] = {16'hfe32, 10'd152, 8'h00, 8'h00, 1'b1};
    ranges[225] = {16'hfeca, 10'd2, 8'h04, 8'h00, 1'b1};
    ranges[226] = {16'ha890, 10'd4, 8'h00, 8'h00, 1'b1};
    // nemo, nemoj, nemor1
    ranges[232] = {16'hf004, 10'd40, 8'h00, 8'h20, 1'b1};
    ranges[233] = {16'hf054, 10'd20, 8'hff, 8'h24, 1'b1};
    ranges[234] = {16'hf07c, 10'd4, 8'h00, 8'h00, 1'b1};
    // pang3, pang3b, pang3j, pang3r1
    ranges[240] = {16'h9726, 10'd140, 8'h00, 8'h09, 1'b1};
    // pnickj
    ranges[248] = {16'h2574, 10'd40, 8'h03, 8'h00, 1'b1};
    ranges[249] = {16'h259e, 10'd80, 8'h03, 8'h00, 1'b1};
    ranges[250] = {16'h8534, 10'd4, 8'h00, 8'h00, 1'b1};
    // punisher, punisherh, punisherj, punisheru
    ranges[256] = {16'h7896, 10'd600, 8'hff, 8'h01, 1'b1};
    ranges[257] = {16'h5b92, 10'd4, 8'h01, 8'h00, 1'b1};
    // qad
    ranges[264] = {16'he96e, 10'd60, 8'h00, 8'h70, 1'b1};
    // qadjr
    ranges[272] = {16'h4ba8, 10'd20, 8'h00, 8'h00, 1'b1};
    ranges[273] = {16'h4bbc, 10'd20, 8'h01, 8'h00, 1'b1};
    ranges[274] = {16'h4bd0, 10'd20, 8'h01, 8'h00, 1'b1};
    ranges[275] = {16'h4be4, 10'd20, 8'h01, 8'h00, 1'b1};
    ranges[276] = {16'h4bf8, 10'd20, 8'h00, 8'h00, 1'b1};
    ranges[277] = {16'h4c0c, 10'd200, 8'h00, 8'h00, 1'b1};
    ranges[278] = {16'h4cd4, 10'd2, 8'h00, 8'h00, 1'b1};
    ranges[279] = {16'h4cd6, 10'd4, 8'hff, 8'h34, 1'b1};
    // qtono2j
    ranges[280] = {16'h50fe, 10'd100, 8'h00, 8'h00, 1'b1};
    ranges[281] = {16'h519e, 10'd96, 8'h00, 8'h00, 1'b1};
    ranges[282] = {16'h51fe, 10'd4, 8'h06, 8'h00, 1'b1};
    // sf2, sf2ea, sf2eb, sf2ed, sf2em, sf2en, sf2j, sf2j17, sf2ja, sf2jc, sf2jf, sf2jh, sf2jl, sf2qp1, sf2qp2, sf2ua, sf2ub, sf2uc, sf2ud, sf2uf, sf2ug, sf2uh, sf2ui, sf2uk
    ranges[288] = {16'hd28a, 10'd48, 8'h00, 8'h20, 1'b1};
    ranges[289] = {16'hd302, 10'd4, 8'h00, 8'h00, 1'b1};
    // sf2acc, sf2acca, sf2ce, sf2ceea, sf2ceja, sf2cejb, sf2cejc, sf2cet, sf2ceua, sf2ceub, sf2ceuc, sf2ceupl, sf2hf, sf2hfj, sf2hfu, sf2rb3
    ranges[296] = {16'hd276, 10'd40, 8'h00, 8'h20, 1'b1};
    ranges[297] = {16'hd2c6, 10'd20, 8'hff, 8'h96, 1'b1};
    ranges[298] = {16'hd2ee, 10'd4, 8'h00, 8'h00, 1'b1};
    // sf2accp2
    ranges[304] = {16'hd276, 10'd39, 8'h00, 8'h4b, 1'b1};
    ranges[305] = {16'hd2ee, 10'd4, 8'h00, 8'h00, 1'b1};
    // sf2red
    ranges[312] = {16'hd276, 10'd40, 8'h02, 8'h20, 1'b1};
    ranges[313] = {16'hd2ee, 10'd4, 8'h02, 8'h53, 1'b1};
    // sf2v004
    ranges[320] = {16'hd276, 10'd48, 8'h01, 8'h20, 1'b1};
    ranges[321] = {16'hd2c6, 10'd24, 8'hff, 8'h9e, 1'b1};
    ranges[322] = {16'hd2ee, 10'd4, 8'h01, 8'h67, 1'b1};
    // sf2yyc
    ranges[328] = {16'hd276, 10'd40, 8'h02, 8'h20, 1'b1};
    ranges[329] = {16'hd2c6, 10'd20, 8'hff, 8'h96, 1'b1};
    ranges[330] = {16'hd2ee, 10'd4, 8'h02, 8'h53, 1'b1};
    // strider, striderj, striderua, strideruc
    ranges[336] = {16'h89aa, 10'd120, 8'hff, 8'h20, 1'b1};
    ranges[337] = {16'h0ca4, 10'd4, 8'h00, 8'h00, 1'b1};
    // varth, varthj, varthjr, varthr1, varthu
    ranges[344] = {16'hf9ea, 10'd80, 8'h00, 8'h01, 1'b1};
    ranges[345] = {16'hfa42, 10'd4, 8'h00, 8'h00, 1'b1};
    // willow, willowj, willowu, willowuo
    ranges[352] = {16'hefc6, 10'd80, 8'h00, 8'h20, 1'b1};
    ranges[353] = {16'hf03e, 10'd4, 8'h00, 8'h00, 1'b1};
end

always @(posedge clk) descriptor <= ranges[{profile[5:0], index}];

assign {address, size, first_byte, last_byte, store} = descriptor;

always @* case(profile)
    8'd1 : length = 10'd404;
    8'd2 : length = 10'd134;
    8'd3 : length = 10'd124;
    8'd4 : length = 10'd352;
    8'd5 : length = 10'd88;
    8'd6 : length = 10'd64;
    8'd7 : length = 10'd444;
    8'd8 : length = 10'd160;
    8'd9 : length = 10'd124;
    8'd10: length = 10'd800;
    8'd11: length = 10'd64;
    8'd12: length = 10'd64;
    8'd13: length = 10'd63;
    8'd14: length = 10'd61;
    8'd15: length = 10'd61;
    8'd16: length = 10'd64;
    8'd17: length = 10'd61;
    8'd18: length = 10'd61;
    8'd19: length = 10'd84;
    8'd20: length = 10'd173;
    8'd21: length = 10'd604;
    8'd22: length = 10'd40;
    8'd23: length = 10'd40;
    8'd24: length = 10'd176;
    8'd25: length = 10'd176;
    8'd26: length = 10'd80;
    8'd27: length = 10'd160;
    8'd28: length = 10'd158;
    8'd29: length = 10'd64;
    8'd30: length = 10'd140;
    8'd31: length = 10'd124;
    8'd32: length = 10'd604;
    8'd33: length = 10'd60;
    8'd34: length = 10'd306;
    8'd35: length = 10'd200;
    8'd36: length = 10'd52;
    8'd37: length = 10'd64;
    8'd38: length = 10'd43;
    8'd39: length = 10'd44;
    8'd40: length = 10'd76;
    8'd41: length = 10'd64;
    8'd42: length = 10'd124;
    8'd43: length = 10'd84;
    8'd44: length = 10'd84;
    default: length = 0;
endcase

endmodule
