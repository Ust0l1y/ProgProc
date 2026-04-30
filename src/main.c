#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include "registers.h"

extern void step(void);
void dump_mem(uint16_t start, uint16_t len)
{
    printf("\n--- MEMORY DUMP [0x%04X .. 0x%04X] ---\n", start, start + len - 1);

    for (uint32_t i = start; i < (uint32_t)(start + len); i += 16) {
        printf("  %04X:  ", (unsigned)i);
        for (int j = 0; j < 16; j++) {
            if (i + j < 0x10000)
                printf("%02X ", cpu.m[i + j]);
            else
                printf("   ");
            if (j == 7) putchar(' ');  
        }

        printf(" |");
        for (int j = 0; j < 16; j++) {
            if (i + j < 0x10000) {
                uint8_t b = cpu.m[i + j];
                putchar(isprint(b) ? b : '.');
            }
        }
        puts("|");
    }
    puts("--------------------------------------");
}

int main(int argc, char **argv)
{
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <program.bin>\n", argv[0]);
        return 1;
    }
    cpu.sp = 0xFFFF;
    cpu.pc = 0x0000;

    FILE *f = fopen(argv[1], "rb");
    if (!f) {
        perror("Error opening file");
        return 1;
    }
    size_t bytes_read = fread(cpu.m, 1, sizeof(cpu.m), f);
    fclose(f);

    printf("Loaded %zu byte(s).\n", bytes_read);
    dump_mem(0x0000, 64);

    puts("\nStarting execution...");
    puts("--------------------------------------");

    while (cpu.pc < 0xFFFF) {
        uint16_t prev_pc = cpu.pc;

        step();
        if (cpu.pc == prev_pc) {
            fprintf(stderr,
                    "\n[ERROR] CPU stuck at PC 0x%04X (opcode 0x%02X)\n",
                    cpu.pc, cpu.m[cpu.pc]);
            break;
        }
    }

    puts("\n--------------------------------------");
    puts("Execution halted.  Final state:");
    printf("  R0: 0x%04X  (%u)\n", cpu.r[0], cpu.r[0]);
    printf("  R1: 0x%04X  (%u)\n", cpu.r[1], cpu.r[1]);
    printf("  R2: 0x%04X  (%u)\n", cpu.r[2], cpu.r[2]);
    printf("  R3: 0x%04X  (%u)\n", cpu.r[3], cpu.r[3]);
    printf("  PC: 0x%04X\n", cpu.pc);
    printf("  SP: 0x%04X\n", cpu.sp);
    printf(" FLG: 0x%02X  (Z=%d N=%d C=%d)\n",
           cpu.flg,
           !!(cpu.flg & ZF),
           !!(cpu.flg & NF),
           !!(cpu.flg & CF));

    dump_mem(0x0000, 64);
    return 0;
}