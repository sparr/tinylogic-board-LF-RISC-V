// Game parts lf_core.v uses, as blackboxes for synthesis.
// Port names follow the game's pin names (spaces as underscores).
(* blackbox *)
module tl_mem64kx8 (input wire [15:0] address, input wire [7:0] data_in, input wire write, input wire clock,
	output wire [7:0] data_out);
endmodule
(* blackbox *)
module tl_regfile32 (input wire [7:0] write_register, input wire [31:0] data_in, input wire write,
	input wire clock, input wire [7:0] read_register_1, input wire [7:0] read_register_2,
	output wire [31:0] register_1, output wire [31:0] register_2);
endmodule
(* blackbox *)
module tl_mem64kx32 (input wire [15:0] address, input wire [31:0] data_in, input wire write, input wire clock,
	output wire [31:0] data_out);
endmodule
