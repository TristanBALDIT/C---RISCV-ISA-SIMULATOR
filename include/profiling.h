//
// Created by trist on 18/12/2025.
//

#ifndef RISCV_ISA_SIMULATOR_PROFILING_H
#define RISCV_ISA_SIMULATOR_PROFILING_H


#include "../include/decode.h"
#include "../include/profiling.h"

struct dict_entry {                 /* dictionnary entry: */
    struct dict_entry *next;        /* next entry in dict. */
    char *instr_name;               /* instruction name */
    int count;                      /* instructiuon count */
};

void basic_profiling(decoded_fields instr, struct dict_entry **dict);
void dump_and_free_profile(struct dict_entry *dict);

#endif //RISCV_ISA_SIMULATOR_PROFILING_H