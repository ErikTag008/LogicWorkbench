module circuit(
	input in0,
	input in1,
	input in2,
	output out11,
	output out12,
	output out13,
	output out14
);
	wire w3;
	wire w4;
	wire w5;
	wire w6;
	wire w7;
	wire w8;
	wire w9;
	wire w10;
	assign w3 = in0 ^ in1;
	assign w4 = w3 ^ in2;
	assign w5 = ~(in0 & in1);
	assign w6 = ~(w3 & in2);
	assign w7 = ~(w5 & w6);
	assign w8 = in0 | in1 | in2;
	assign w9 = ~(w8);
	assign w10 = in0 & in1 & in2;
	assign out11 = w4;
	assign out12 = w7;
	assign out13 = w9;
	assign out14 = w10;
endmodule
