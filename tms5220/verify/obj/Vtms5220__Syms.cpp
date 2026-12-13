// Verilated -*- C++ -*-
// DESCRIPTION: Verilator output: Symbol table implementation internals

#include "Vtms5220__Syms.h"
#include "Vtms5220.h"



// FUNCTIONS
Vtms5220__Syms::~Vtms5220__Syms()
{
}

Vtms5220__Syms::Vtms5220__Syms(VerilatedContext* contextp, Vtms5220* topp, const char* namep)
    // Setup locals
    : VerilatedSyms{contextp}
    , __Vm_namep(namep)
    , __Vm_didInit(false)
    // Setup submodule names
{
    // Pointer to top level
    TOPp = topp;
    // Setup each module's pointers to their submodules
    // Setup each module's pointer back to symbol table (for public functions)
    TOPp->__Vconfigure(this, true);
}
