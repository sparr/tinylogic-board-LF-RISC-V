// One-off control logic of the course core (from lf_core.v): instruction decode, branch condition select,
// register write enable, and PC select. Comparisons come in as inputs: they are datapath (a subtractor).
module lf_control(input wire [31:0] instr, input wire eq, input wire ltu, input wire s1, input wire s2,
  output wire is_add, is_addi, is_and, is_andi, is_auipc, is_b_instr, is_beq, is_bge, is_bgeu, is_blt, is_bltu, is_bne, is_i_instr, is_j_instr, is_jal, is_jalr, is_load, is_lui, is_or, is_ori, is_r_instr, is_s_instr, is_sll, is_slli, is_slt, is_slti, is_sltiu, is_sltu, is_sra, is_srai, is_srl, is_srli, is_sub, is_u_instr, is_xor, is_xori, rd_valid, rs1_valid, rs2_valid, imm_valid, funct3_valid, funct7_valid,
  output wire taken_br, output wire rf1_wr_en, output wire pc_sel_br, output wire pc_sel_jalr);
  wire [10:0] dec_bits; wire [2:0] funct3; wire [6:0] opcode, funct7; wire [4:0] rd;
  assign is_add = ((dec_bits & 11'b11111111111) == 11'b00000110011);
  assign is_addi = ((dec_bits & 11'b01111111111) == 11'b00000010011);
  assign is_and = ((dec_bits & 11'b11111111111) == 11'b01110110011) ;
  assign is_andi = ((dec_bits & 11'b01111111111) == 11'b01110010011) ;
  assign is_auipc = ((dec_bits & 11'b00001111111) == 11'b00000010111) ;
  assign is_b_instr = ((instr[6:2] & 5'b11111) == 5'b11000);
  assign is_beq = ((dec_bits & 11'b01111111111) == 11'b00001100011);
  assign is_bge = ((dec_bits & 11'b01111111111) == 11'b01011100011);
  assign is_bgeu = ((dec_bits & 11'b01111111111) == 11'b01111100011);
  assign is_blt = ((dec_bits & 11'b01111111111) == 11'b01001100011);
  assign is_bltu = ((dec_bits & 11'b01111111111) == 11'b01101100011);
  assign is_bne = ((dec_bits & 11'b01111111111) == 11'b00011100011);
  assign is_i_instr = ((instr[6:2] & 5'b11110) == 5'b00000) || ((instr[6:2] & 5'b11101) == 5'b00100) || ((instr[6:2] & 5'b11111) == 5'b11001) ;
  assign is_j_instr = ((instr[6:2] & 5'b11111) == 5'b11011);
  assign is_jal = ((dec_bits & 11'b00001111111) == 11'b00001101111) ;
  assign is_jalr = ((dec_bits & 11'b01111111111) == 11'b00001100111) ;
  assign is_load = opcode == 7'b0000011 ;
  assign is_lui = ((dec_bits & 11'b00001111111) == 11'b00000110111) ;
  assign is_or = ((dec_bits & 11'b11111111111) == 11'b01100110011) ;
  assign is_ori = ((dec_bits & 11'b01111111111) == 11'b01100010011) ;
  assign is_r_instr = ((instr[6:2] & 5'b11111) == 5'b01011) || ((instr[6:2] & 5'b11101) == 5'b01100) || ((instr[6:2] & 5'b11111) == 5'b10100) ;
  assign is_s_instr = ((instr[6:2] & 5'b11110) == 5'b01000);
  assign is_sll = ((dec_bits & 11'b11111111111) == 11'b00010110011) ;
  assign is_slli = ((dec_bits & 11'b11111111111) == 11'b00010010011) ;
  assign is_slt = ((dec_bits & 11'b11111111111) == 11'b00100110011) ;
  assign is_slti = ((dec_bits & 11'b01111111111) == 11'b00100010011) ;
  assign is_sltiu = ((dec_bits & 11'b01111111111) == 11'b00110010011) ;
  assign is_sltu = ((dec_bits & 11'b11111111111) == 11'b00110110011) ;
  assign is_sra = ((dec_bits & 11'b11111111111) == 11'b11010110011) ;
  assign is_srai = ((dec_bits & 11'b11111111111) == 11'b11010010011) ;
  assign is_srl = ((dec_bits & 11'b11111111111) == 11'b01010110011) ;
  assign is_srli = ((dec_bits & 11'b11111111111) == 11'b01010010011) ;
  assign is_sub = ((dec_bits & 11'b11111111111) == 11'b10000110011) ;
  assign is_u_instr = ((instr[6:2] & 5'b10111) == 5'b00101);
  assign is_xor = ((dec_bits & 11'b11111111111) == 11'b01000110011) ;
  assign is_xori = ((dec_bits & 11'b01111111111) == 11'b01000010011) ;
  assign dec_bits = {funct7[5], funct3, opcode};
  assign funct3 = instr[14:12];
  assign opcode = instr[6:0];
  assign funct7 = instr[31:25];
  assign rd = instr[11:7];
  assign rd_valid = is_r_instr || is_i_instr || is_u_instr || is_j_instr;
  assign rs1_valid = is_r_instr || is_i_instr || is_s_instr || is_b_instr;
  assign rs2_valid = is_r_instr || is_s_instr || is_b_instr ;
  assign imm_valid = is_i_instr || is_s_instr || is_b_instr || is_u_instr || is_j_instr;
  assign funct3_valid = is_r_instr || is_i_instr || is_s_instr || is_b_instr;
  assign funct7_valid = is_r_instr;
  wire lt = ltu ^ (s1 != s2);
  assign taken_br = is_beq ? eq : is_bne ? !eq : is_blt ? lt : is_bge ? !lt : is_bltu ? ltu : is_bgeu ? !ltu : 1'b0;
  assign rf1_wr_en = rd_valid && (rd != 5'b0);
  assign pc_sel_br = taken_br || is_jal;
  assign pc_sel_jalr = is_jalr;
endmodule
