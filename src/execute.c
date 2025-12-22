#include "../include/execute.h"

int handleRType(decoded_fields instr, Hart *hart) {
    uint32_t rs1 = hart->regs[instr.r.rs1]; // Soucre register
    uint32_t rs2 = hart->regs[instr.r.rs2]; // Source register
    uint32_t result = 0; // The value to place in the destination register
    int32_t s1 = (int32_t)rs1;
    int32_t s2 = (int32_t)rs2;


    switch (instr.r.funct7) {
        case F7_0000001:    // M ext.
            switch (instr.r.funct3) {

            case F3_000:    // MUL
                    result = (uint32_t)((int64_t)s1 * (int64_t)s2);
                    break;

            case F3_001:    // MULH
                    result = (uint32_t)(((int64_t)s1 * (int64_t)s2) >> 32);
                    break;

            case F3_010:    // MULHSU
                    result = (uint32_t)(((int64_t)s1 * (uint64_t)rs2) >> 32);
                    break;

            case F3_011:    // MULHU
                    result = (uint32_t)(((uint64_t)rs1 * (uint64_t)rs2) >> 32);
                    break;

            case F3_100:    // DIV
                    if (s2 == 0) result = 0xFFFFFFFF;
                    else if (s1 == INT32_MIN && s2 == -1) result = INT32_MIN;
                    else result = (uint32_t)(s1 / s2);
                    break;

            case F3_101:    // DIVU
                    if (rs2 == 0) result = 0xFFFFFFFF;
                    else result = rs1 / rs2;
                    break;

            case F3_110:    // REM
                    if (s2 == 0) result = (uint32_t)s1;
                    else if (s1 == INT32_MIN && s2 == -1) result = 0;
                    else result = (uint32_t)(s1 % s2);
                    break;

            case F3_111:    // REMU
                    if (rs2 == 0) result = rs1;
                    else result = rs1 % rs2;
                    break;

            default:
                    return -1;
            }
            break;
        default:            // Base ISA
            switch (instr.r.funct3) {
                case F3_000: // ADD or SUB
                    // ADD: funct7 = 0x00
                    // SUB: funct7 = 0x20
                    result = (instr.r.funct7 == F7_0100000)
                        ? rs1 - rs2
                        : rs1 + rs2;
                    break;

                case F3_001: // SLL
                    // Shift logical left
                    result = rs1 << (rs2 & 0x1F);
                    break;

                case F3_010: // SLT
                    // SLT: set less than (signed)
                    result = ((int32_t) rs1 < (int32_t) rs2) ? 1 : 0;
                    break;

                case F3_011: // SLTU
                    // SLTU: set less than (unsigned)
                    result = (rs1 < rs2) ? 1 : 0;
                    break;

                case F3_100: // XOR
                    result = rs1 ^ rs2;
                    break;

                case F3_101: // SRL or SRA
                    // SRL: funct7 = 0x00
                    // SRA: funct7 = 0x20
                    result = (instr.r.funct7 == F7_0100000)
                        ? ((int32_t) rs1 >> (rs2 & 0x1F))   // SRA: shift right arithmetic (sign preserved)
                        : (rs1 >> (rs2 & 0x1F));    // SRL: shift right logical
                    break;

                case F3_110: // OR
                    result = rs1 | rs2;
                    break;

                case F3_111: // AND
                    result = rs1 & rs2;
                    break;

                default: // Unknown funct3
                    return -1;
            }
    }


    
    // Prevents destination register from updating if its the x0 (ZERO) register
    if (instr.r.rd != ZERO) {
        hart->regs[instr.r.rd] = result;
    }

    return 0;
}
int handleIArithmetic(decoded_fields instr, Hart *hart) {
    uint32_t rs1 = hart->regs[instr.i.rs1]; // source register
    imm_t imm = instr.i.imm; // imm value
    uint32_t result = 0; // The value to place in the destination register

    switch (instr.i.funct3) {
        case F3_000: // ADDI
            // Add 
            result = rs1 + imm;
            break;

        case F3_010: // SLTI, set less than imm (signed)
            // if rs1 < imm (signed) than 1, else 0
            result = ((int32_t)rs1 < (int32_t)imm) ? 1 : 0;
            break;

        case F3_011: // SLTIU, set less than imm (unsigned)
            // if rs1 < imm (unsigned) than set to 1, else 0
            result = (rs1 < (uint32_t)imm) ? 1 : 0;
            break;

        case F3_100: // XORI
            // Bitwise XOR 
            result = rs1 ^ imm;
            break;

        case F3_110: // ORI
            // Bitwise OR 
            result = rs1 | imm;
            break;

        case F3_111: // ANDI
            // Bitwise AND 
            result = rs1 & imm;
            break;

        case F3_001: // SLLI, Shift left logical imm
            // Shifts rs1 left by imm[4:0]; only lower 5 bits of imm are used
            result = rs1 << (imm & 0x1F);
            break;

        case F3_101: // SRLI/SRAI, shift right logical/arithmetic imm
            // Uses imm[4:0] as shift amount; imm[10:5], distinguishes SRLI vs SRAI
            if ((imm >> 5) == 0x00) {
                // SRLI, logical shift  (fills with zeros)
                result = rs1 >> (imm & 0x1F);
            } else if ((imm >> 5) == 0x20) {
                // SRAI, arithmetic shift (preserve sign)
                result = ((int32_t)rs1 >> (imm & 0x1F));
            } else {
                return -1; // Invalid shift encoding
            }
            break;

        default:
            return -1; // invalid funct3 code
    }

    // Prevents destination register from updating if its the x0 (ZERO) register.
    if (instr.i.rd != ZERO) {
        hart->regs[instr.i.rd] = result;
    }

    return 0;
}
int handleILoad(decoded_fields instr, Memory *memory, Hart *hart) {
    uint32_t rs1 = hart->regs[instr.i.rs1];
    imm_t offset = instr.i.imm;
    uint32_t address = rs1 + offset; // Memory address to load from
    uint32_t result = 0; // The value to place in the destination register

    switch (instr.i.funct3) {
        case F3_000: // LB, Load Byte (8 bits, signed)
            result = loadB(memory, address);
            break;

        case F3_001: // LH, Load halfword (16 bits, signed)
            result = loadHW(memory, address);
            break;

        case F3_010: // LW, Load word (32 bits, signed)
            result = loadW(memory, address);
            break;

        case F3_100: // LBU, Load byte (8 bits, unsigned)
            result = loadBU(memory, address);
            break;

        case F3_101: // LHU — Load halfword (16 bits, unsigned)
            result = loadHWU(memory, address);
            break;

        default:
            return -1; // Invalid load funct3
    }

    // Prevents destination register from updating if its the x0 (ZERO) register
    if (instr.i.rd != ZERO) {
        hart->regs[instr.i.rd] = result;
    }

    return 0;
}
int handleJALR(decoded_fields instr, Hart *hart){
    uint32_t rs1 = hart->regs[instr.i.rs1]; // Soucre register
    imm_t offset = instr.i.imm; 
    uint32_t target = (rs1 + offset) & 0xFFFFFFFE;

    // Like JAL, if we are jumping we need to store the return address (current PC + 4) 
    if (instr.i.rd != ZERO) { // If rd is x0, then we cannot override it (ie. we aren't returning)
        hart->regs[instr.i.rd] = hart->pc + 4;
    }

    hart->pc = target;
    return 0;
}
int handleECALL(Memory *memory, Hart *hart){
    // Load a7 and a0 to identify ecall 
    uint32_t a0 = hart->regs[A0];
    uint32_t a7 = hart->regs[A7];

    // ECALL's from Ripes documentation
    switch (a7) {
        case 1: // Prints the value located in a0 as a signed int
            printf("%d", (int32_t) a0);
            break;
        case 2: // Prints the value located in a0 as a floating point number
            printf("%f", *(float *) &a0);
            break;
        case 4: // Prints the null-terminated string located at address in a0
            char buf[256];
            size_t idx = 0;
            uint32_t addr = a0;
            while(1){ 
                uint8_t c = loadB(memory, addr++);
                if (c == '\0') {
                    if (idx > 0) {
                        fwrite(buf, 1, idx, stdout);
                    }
                    break;
                }
                buf[idx++] = (char)c;
                if (idx == sizeof(buf)) {
                    fwrite(buf, 1, idx, stdout);
                    idx = 0;
                }
            }
            break;
        case 10: // Halts the simulator
            hart->running = false;
            return 1; // By returning 1 we signal to the main loop to exit
        case 11: // Prints the value located in a0 as an ASCII character
            printf("%c", (char) a0); // Assuming that a0 is a valid ASCII char
            break;
        case 34: // Prints the value located in a0 as a hex number
            printf("0x%X", a0);
            break;
        case 35: // Prints the value located in a0 as a binary number
            for(int i = 31; i>= 0 ; i--){ // From MSB to LSB
                char a = (a0 & (1U << i)) ? '1' : '0'; // Masks each bit (one by one) in a0 to determine what to print
                printf("%c", a);
            }
            break;
        case 36: // Prints the value located in a0 as an unsigned integer
            printf("%u", a0);
            break;
        case 93: // Halts the simulator and exits with status code in a0
            hart->running = false;
            return 1; // By returning 1 we signal to the main loop to exit
        default:
            return -1; // Unknown ECALL type
    }
    return 0;
}
int handleIType(decoded_fields instr, Memory *memory, Hart *hart){
    switch (instr.opcode) {
        case IMM: // Arithmetic/logical immediates
            return handleIArithmetic(instr, hart);
        case LOAD: // Loads from memory
            return handleILoad(instr, memory, hart);
        case JALR: // Jump and link register
            return handleJALR(instr, hart);
        case SYSTEM: // Handles the ecall instructions
            switch (instr.i.funct3) {
                case F3_000:
                    return handleECALL(memory, hart);
                default :
                    return handleCSR(instr, hart);
            }
        default:
            return -1; // Unknown I-type opcode
    }
}
int handleSType(decoded_fields instr, Memory *memory, Hart *hart){
    uint32_t rs1 = hart->regs[instr.s.rs1];
    uint32_t rs2 = hart->regs[instr.s.rs2];
    imm_t offset = instr.s.imm;
    uint32_t address = rs1 + offset;

    switch (instr.s.funct3) {
        case F3_000: // Store byte
            // rs2 & 0xFF (8 bit mask), ensures we only store 8 bits (a byte)
            storeByte(memory->data, address,  rs2 & 0xFF);
            break;
        case F3_001: // Store halfword
            // rs2 & 0xFFFF (16 bit mask), ensures we only store 16 bits (halfword)
            storeHalfword(memory->data, address,  rs2 & 0xFFFF);
            break;
        case F3_010: // Store word
            // rs2 (without a mask), as we want the whole 32 bits (word)
            storeWord(memory->data, address,  rs2 );
            break;
        default:
            return -1; // Invalid S-Type funct3
    }

    return 0;

}
int handleUType(decoded_fields instr, Hart *hart){
    switch (instr.opcode) {
        case LUI: // Load Upper Immediate (loads 20 bit imm (<< 12) into upper 20 bits of reg)
            // rd = imm
            if(instr.u.rd != ZERO){
                hart->regs[instr.u.rd] = instr.u.imm;
            }
            break;
        case AUIPC: // Add Upper Immediate to PC (adds 20 bit imm (<< 12) to PC)
            if(instr.u.rd != ZERO){
                // rd = PC + imm
                hart->regs[instr.u.rd] = hart->pc + instr.u.imm;
            }
            break;
        default:
            return -1; // Invalid U-Type opcode
    }

    return 0;
}
int handleBType(decoded_fields instr, Hart *hart) {
    uint32_t rs1 = hart->regs[instr.b.rs1]; // Source register
    uint32_t rs2 = hart->regs[instr.b.rs2]; // Source register
    imm_t pcOffset = instr.b.imm; //

    int shouldBranch = 0;

    switch(instr.b.funct3){
        case F3_000: // BEQ
            // Branch if equal
            shouldBranch = (rs1 == rs2);
            break;
        case F3_001: // BNE
            // Branch if not equal
            shouldBranch = (rs1 != rs2);
            break;
        case F3_100: // BLT
            // Branch if less than (signed)
            shouldBranch = ((int32_t)(rs1) < (int32_t)(rs2));
            break;
        case F3_101: // BGE
            // Branch if greater than or equal (signed)
            shouldBranch = ((int32_t)(rs1) >= (int32_t)(rs2));
            break;
        case F3_110: // BLTU
            // Branch if less than (unsigned)
            shouldBranch = (rs1 < rs2);
            break;
        case F3_111: // BGEU
            // Branch if greater tahn or equal (unsigned)
            shouldBranch = (rs1 >= rs2);
            break;
        default:
            return -1; // Invalid B-Type funct3
    }

    if(shouldBranch == 1){
        hart->pc += pcOffset;
    }else{
        hart->pc += 4; // DONT ALSO INCREMENT PC IN MAIN
    }

    return 0;
}
int handleJType(decoded_fields instr, Hart *hart) {
    imm_t pcOffset = instr.j.imm;

    // Since we are jumping we need to store the return address (current PC + 4) 
    if (instr.j.rd != ZERO){  // If rd is x0, then we cannot override it (ie. we aren't returning)
        hart->regs[instr.j.rd] = hart->pc + 4;
    }
    hart->pc += pcOffset;

    return 0;
}

int executeInstruction(decoded_fields instr, Memory *memory, Hart *hart){
    switch(instr.instrType){
    case R_TYPE:
        return handleRType(instr, hart);
    case I_TYPE:
        return handleIType(instr, memory, hart);
    case S_TYPE:
        return handleSType(instr, memory, hart);
    case U_TYPE:
        return handleUType(instr, hart);
    case B_TYPE:
        return handleBType(instr, hart);
    case J_TYPE:
        return handleJType(instr, hart);
    default:
        return -1;
    }
}

int handleCSR(decoded_fields instr, Hart *hart) {
    uint32_t* csr =  csr_map(hart, instr.i.imm) ;

    if (!csr) {
        printf("Illegal CSR: 0x%x\n", instr.i.imm);
        return -1;
    }

    switch (instr.i.funct3) {
        case F3_001: // CSRRW

            if (instr.i.rd != ZERO) {
                hart->regs[instr.i.rd] = *csr;
            }
            *csr = hart->regs[instr.i.rs1];
            break;

        case F3_010: // CSRRS

            if (instr.i.rd != ZERO) {
                hart->regs[instr.i.rd] = *csr;
            }
            *csr = *csr | hart->regs[instr.i.rs1];
            break;

        case F3_011: // CSRRC

            if (instr.i.rd != ZERO) {
                hart->regs[instr.i.rd] = *csr;
            }
            *csr = *csr & ~hart->regs[instr.i.rs1];
            break;

        case F3_101: // CSRRWI

            if (instr.i.rd != ZERO) {
                hart->regs[instr.i.rd] = *csr;
            }
            *csr = (uint32_t) instr.i.rs1;
            break;

        case F3_110: // CSRRSI

            if (instr.i.rd != ZERO) {
                hart->regs[instr.i.rd] = *csr;
            }
            *csr = *csr | (uint32_t) instr.i.rs1;
            break;

        case F3_111: // CSRRCI

            if (instr.i.rd != ZERO) {
                hart->regs[instr.i.rd] = *csr;
            }
            *csr = *csr | ~(uint32_t) instr.i.rs1;
            break;

        default:
            return -1; // Invalid CSR funct3
    }
}