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
    uint32_t mstatus;
    uint32_t mtvec;
    uint32_t mepc;
    uint32_t mcause;
    uint32_t mie;
    uint32_t mip;
    uint32_t mhartid;
} CSRState;

typedef struct {
    uint64_t pc;
    uint64_t regs[NUM_REGS];
    CSRState csr;
    int hartid;
    bool running;
} Hart;

static inline uint32_t* csr_map(Hart *hart, uint16_t addr) {
    switch(addr) {
        case 0x300: return &hart->csr.mstatus;
        case 0x305: return &hart->csr.mtvec;
        case 0x341: return &hart->csr.mepc;
        case 0x342: return &hart->csr.mcause;
        case 0x304: return &hart->csr.mie;
        case 0x344: return &hart->csr.mip;
        case 0xF14: return &hart->csr.mhartid;
        default: return NULL; // illegal CSR
    }
}

void init_hart(Hart *hart, int hart_index, uint64_t reset_pc);

#endif //RISCV_ISA_SIMULATOR_HART_H