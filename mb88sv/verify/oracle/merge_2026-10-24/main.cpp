// MB88 fleet-merge unit test driver (MB88-2026-10-24): clocks tb_mb88_diff until it calls $finish.
#include "Vtb_mb88_diff.h"
#include "verilated.h"
int main(int argc, char **argv)
{
    Verilated::commandArgs(argc, argv);
    Vtb_mb88_diff *top = new Vtb_mb88_diff;
    top->clk = 0; top->eval();
    while (!Verilated::gotFinish()) { top->clk = 1; top->eval(); top->clk = 0; top->eval(); }
    top->final(); delete top;
    return 0;
}
