#include "hart.h"

void init_hart(Hart *hart, int hart_index, uint64_t reset_pc) {
    hart->hartid = hart_index;
    hart->csr.mhartid = hart_index;
    hart->pc = reset_pc;
    hart->running = true;

    for (int i = 0; i < NUM_REGS; i++)
        hart->regs[i] = 0;

    hart->csr.mstatus = 0;
    hart->csr.mtvec   = 0;
    hart->csr.mepc    = reset_pc;
    hart->csr.mie     = 0;
    hart->csr.mip     = 0;
}