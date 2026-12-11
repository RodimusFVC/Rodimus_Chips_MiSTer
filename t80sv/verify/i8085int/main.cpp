// 8085 interrupt bench driver: toggles clk until tb85 sets done
#include "Vtb85.h"
#include "verilated.h"
int main(int argc, char** argv) {
    Verilated::commandArgs(argc, argv);
    Vtb85* t = new Vtb85;
    t->clk = 0; t->eval();
    while (!t->done && !Verilated::gotFinish()) { t->clk = !t->clk; t->eval(); }
    t->final(); delete t; return 0;
}
