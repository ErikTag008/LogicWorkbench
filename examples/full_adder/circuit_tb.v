`timescale 1ns/1ps

module circuit_tb;
	reg a, b, cin;
	wire sum, carry, all_zero, all_one;

	integer i;
	integer errors;
	reg [3:0] expected;

	circuit dut(
		.in0(a),
		.in1(b),
		.in2(cin),
		.out11(sum),
		.out12(carry),
		.out13(all_zero),
		.out14(all_one)
	);

	initial begin
		errors = 0;
		$display("a b cin | carry sum zero one");

		for (i = 0; i < 8; i = i + 1) begin
			{a, b, cin} = i[2:0];
			#10;

			expected[3:2] = a + b + cin;
			expected[1] = (i == 0);
			expected[0] = (i == 7);

			$display("%b %b  %b  |   %b    %b   %b    %b", a, b, cin, carry, sum, all_zero, all_one);

			if ({carry, sum, all_zero, all_one} !== expected) begin
				errors = errors + 1;
				$display("  MISMATCH: expected %b", expected);
			end
		end

		if (errors == 0) $display("PASS: all 8 rows match");
		else $display("FAIL: %0d rows are wrong", errors);
		$stop;
	end
endmodule
