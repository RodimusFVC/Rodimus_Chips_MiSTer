// t80sv 8085 interrupt bench: t80sv_T80pa_phx, Mode 0 + I8080 + I8085, 64K RAM, command port 10h drives the pins
module tb85 (input logic clk, output logic done);
logic [7:0] mem [0:65535];
initial $readmemh("prog.hex", mem);
logic        rst_n = 1'b0, cen_p = 1'b0, cen_n = 1'b0, ph = 1'b0;
logic        r55 = 1'b0, r65 = 1'b0, r75 = 1'b0, trp = 1'b0, sid = 1'b0;
int          cyc = 0, p75 = 0, d75 = 0;
logic [15:0] a;
logic  [7:0] dout, di;
logic        m1_n, mreq_n, iorq_n, rd_n, wr_n, rfsh_n, halt_n, sod, wr_d = 1'b1;
t80sv_T80pa_phx #(.Mode(0)) cpu (
    .RESET_n(rst_n), .CLK(clk), .CEN_p(cen_p), .CEN_n(cen_n), .WAIT_n(1'b1), .INT_n(1'b1), .NMI_n(1'b1),
    .BUSRQ_n(1'b1), .M1_n(m1_n), .MREQ_n(mreq_n), .IORQ_n(iorq_n), .RD_n(rd_n), .WR_n(wr_n), .RFSH_n(rfsh_n),
    .HALT_n(halt_n), .BUSAK_n(), .OUT0(1'b0), .A(a), .DI(di), .DO(dout), .R800_mode(1'b0), .REG(), .DIRSet(1'b0),
    .DIR(212'd0), .I8080(1'b1), .I8085(1'b1), .RIM_D({sid, 7'h55}), .SOD(sod),
    .RST55(r55), .RST65(r65), .RST75(r75), .TRAP(trp));
assign di = mem[a];
always_ff @(posedge clk) begin
    cyc <= cyc + 1;
    ph <= ~ph; cen_p <= ph; cen_n <= ~ph;
    if (cyc == 20) rst_n <= 1'b1;
    wr_d <= wr_n;
    if (p75 > 0) begin p75 <= p75 - 1; r75 <= p75 > 1; end
    if (d75 > 0) begin d75 <= d75 - 1; if (d75 == 1) p75 <= 20; end
    if (rst_n && cyc > 30 && !wr_n && wr_d && !mreq_n) begin
        mem[a] <= dout;
        $display("W %04x %02x", a, dout);
        if (a == 16'h9000) done <= 1'b1;
    end
    if (rst_n && cyc > 30 && !wr_n && wr_d && !iorq_n && a[7:0] == 8'h10) begin
        case (dout)
        8'd1: p75 <= 20;  8'd2: r65 <= 1'b1;  8'd3: r65 <= 1'b0;  8'd4: r55 <= 1'b1;  8'd5: r55 <= 1'b0;
        8'd6: trp <= 1'b1; 8'd9: trp <= 1'b0; 8'd7: sid <= 1'b1;  8'd8: sid <= 1'b0;  8'd10: d75 <= 400;
        8'd11: $display("SOD %0d", sod);
        default: $display("BADCMD %02x", dout);
        endcase
    end
    if (cyc > 400000) begin $display("TIMEOUT"); done <= 1'b1; end
end
initial done = 1'b0;
endmodule
