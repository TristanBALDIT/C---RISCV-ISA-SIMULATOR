//
// Created by trist on 19/12/2025.
//

#ifndef RISCV_ISA_SIMULATOR_HART_H
#define RISCV_ISA_SIMULATOR_HART_H

#include <stdbool.h>
#include <stdint.h>


#define NUM_REGS 32
#define NHARTS  4

typedef struct {
    uint64_t mstatus;
    uint64_t mtvec;
    uint64_t mepc;
    uint64_t mcause;
    uint64_t mie;
    uint64_t mip;
    uint64_t mhartid;
} CSRState;

typedef struct {
    uint64_t pc;
    uint64_t regs[NUM_REGS];
    CSRState csr;
    int hartid;
    bool running;
} Hart;

void init_hart(Hart *hart, int hart_index, uint64_t reset_pc);

#endif //RISCV_ISA_SIMULATOR_HART_H