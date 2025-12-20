
#include "../include/decode.h"
#include "../include/registers.h"
#include "../include/execute.h"
#include "../include/profiling.h"




void basic_profiling(decoded_fields instr, struct dict_entry **dict) {
    const char *name;

    switch (instr.instrType) {
        case R_TYPE:
            if (instr.r.funct3 == F3_000 || instr.r.funct3 == F3_101) {
                name = funct7Name(instr.opcode, instr.r.funct3, instr.r.funct7);
            } else {
                name = funct3Name(instr.opcode, instr.r.funct3, instr.r.funct7);
            }
            break;
        case I_TYPE:
            if (instr.opcode == SYSTEM) {
                name = "ECALL";
            } else if (instr.opcode == JALR) {
                name = "JALR";
            } else{
                name = funct3Name(instr.opcode, instr.i.funct3, instr.r.funct7);
            }
            break;
        case S_TYPE:
            name = funct3Name(instr.opcode, instr.s.funct3, instr.r.funct7); // funct7 not useful
            break;
        case U_TYPE:
            name = opcodeName(instr.opcode);
            break;
        case B_TYPE:
            name = funct3Name(instr.opcode, instr.b.funct3, instr.r.funct7); // funct7 not useful
            break;
        case J_TYPE:
            name = opcodeName(instr.opcode);
            break;
        default:
            name = "UNKNOWN";
            break;
    }


    /* Search existing entries */
    struct dict_entry *entry = *dict;
    while (entry) {
        if (strcmp(entry->instr_name, name) == 0) {
            entry->count++;
            return;
        }
        entry = entry->next;
    }

    /* Not found → create new entry */
    entry = malloc(sizeof *entry);
    if (!entry) {
        perror("malloc error");
        return;
    }

    entry->instr_name = name;   // NO strdup needed
    entry->count = 1;
    entry->next = *dict;
    *dict = entry;
}

/* Dump dictionary */
void dump_and_free_profile(struct dict_entry *dict) {
    struct dict_entry *next;
    while (dict) {
        printf("%-10s : %d\n", dict->instr_name, dict->count);
        next = dict->next;
        free(dict);   // free the node immediately
        dict = next;
    }
}