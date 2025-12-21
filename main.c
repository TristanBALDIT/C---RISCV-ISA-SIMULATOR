//
// Created by trist on 27/10/2025.
//
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "include/decode.h"
#include "include/registers.h"
#include "include/execute.h"
#include "include/memory.h"
#include "include/profiling.h"
#include "include/hart.h"


// HART Setup
Hart harts[NHARTS];

int main(int argc, char *argv[]) {
    int profiling_enabled = 0;
    int nhart = 1;
    bool all_halted = false;
    struct dict_entry *profiling_dict = NULL;

    if (argc == 1) {
        printf("Usage: %s [-p] [-m] <binary_file>\n", argv[0]);
        return 1;
    }

    /* Parse arguments */
    for (int i = 1; i < argc-1; i++) {
        if (strcmp(argv[i], "-p") == 0) {
            profiling_enabled = 1;
        } else if (strcmp(argv[i], "-m") == 0) {
           nhart = NHARTS;
        } else if (argv[i][0] == '-') {
            printf("Unknown option: %s\n", argv[i]);
            printf("Usage: %s [-p] [-m] <binary_file>\n", argv[0]);
            return 1;
        }
    }


    for (int i = 0; i < nhart; i++) {
        init_hart(&harts[i], i, MEM_BASE);
    }


    Memory mem;
    mem.size = MEM_SIZE;
    mem.data = (uint8_t *)calloc(mem.size, sizeof(uint8_t));
    if (!mem.data) {
        fprintf(stderr, "Memory allocation failed\n");
        return 1;
    }

    FILE *file = fopen(argv[argc-1], "rb");
    if (!file) {
        perror("Failed to open file");
        free(mem.data);
        return 1;
    }

    fseek(file, 0, SEEK_END);
    long fsize = ftell(file);
    fseek(file, 0, SEEK_SET);

    if (fsize < 0 || fsize > mem.size) {
        fprintf(stderr, "File too big\n");
        fclose(file);
        free(mem.data);  
        return 1;
    }

    fread(&mem.data[0], 1, fsize, file);
    fclose(file);

    printf("Loaded %ld bytes into memory\n", fsize);


    while (!all_halted) {
        all_halted = true;

        for (int h = 0; h < nhart; h++) {
            Hart *hart = &harts[h];

            if (!hart->running) continue; // skip halted HARTs

            if (hart->pc >= fsize) {
                hart->running = false;
                continue;
            }

            all_halted = false; // at least one HART is still running and executing

            uint32_t instr = loadW(&mem, hart->pc);
            decoded_fields decoded = decodeInstruction(instr);

            if (profiling_enabled) {
                basic_profiling(decoded, &profiling_dict);
            }

            int status = executeInstruction(decoded, &mem, hart);

            if (status == 1) {
                printf("\nHART %d halted by ECALL\n", hart->hartid);
                continue;
            }

            if (status == -1) {
                printf("Instruction unknown on HART %d :  0x%08X \n", hart->hartid, instr);
                return -1;
            }

            // Advance PC unless modified by branch/jump
            if (decoded.instrType != B_TYPE && decoded.instrType != J_TYPE
                && !(decoded.instrType == I_TYPE && decoded.opcode == JALR)) {
                hart->pc += 4;
            }
        }
    }


    // Have some logic to flush registers to a file...
    dumpRegisterContents(harts, nhart);

    if (profiling_enabled) {
        dump_and_free_profile(profiling_dict);
    }

    if (nhart == 1) {
        int wroteFile = dumpRegisterContentsFile(argv[argc-1], harts);

        if(wroteFile < 0){
            perror("Failed to write register to a file\n");
            free(mem.data);
            return 1;
        }
    }

    free(mem.data);  
    return 0;
}