/*
 * sasm – Simple Assembler for the custom VM (proccesor)
 *
 * Usage:  sasm <source.asm> <output.bin>
 *
 * Two-pass assembler:
 *   Pass 1 – scan labels and compute instruction sizes.
 *   Pass 2 – emit binary, resolve label references.
 *
 * Instruction set summary:
 *   SET  Rx, imm16    – load 16-bit immediate             [4 bytes]
 *   LD   Rx, Ry       – Rx = mem[Ry]                      [3 bytes]
 *   ST   Rx, Ry       – mem[Rx] = Ry (low byte)           [3 bytes]
 *   ADD  Rx, Ry       – Rx += Ry                          [3 bytes]
 *   SUB  Rx, Ry       – Rx -= Ry                          [3 bytes]
 *   MUL  Rx, Ry       – Rx *= Ry                          [3 bytes]
 *   DIV  Rx, Ry       – R0=Rx/Ry, R1=Rx%Ry               [3 bytes]
 *   CMP  Rx, Ry       – set flags from Rx-Ry              [3 bytes]
 *   AND  Rx, Ry       – Rx &= Ry                          [3 bytes]
 *   OR   Rx, Ry       – Rx |= Ry                          [3 bytes]
 *   XOR  Rx, Ry       – Rx ^= Ry                          [3 bytes]
 *   NOT  Rx            – Rx = ~Rx                          [2 bytes]
 *   SHL  Rx            – Rx <<= 1                          [2 bytes]
 *   SHR  Rx            – Rx >>= 1                          [2 bytes]
 *   PUSH Rx            – push Rx onto stack                [2 bytes]
 *   POP  Rx            – pop into Rx                       [2 bytes]
 *   CALL addr          – call subroutine                   [3 bytes]
 *   RET                – return from subroutine            [1 byte ]
 *   JMP  addr          – unconditional jump                [3 bytes]
 *   JZ   Rx, addr      – jump if Rx == 0                   [4 bytes]
 *   OUT  Rx            – print char in Rx                  [2 bytes]
 *   IN   Rx            – read char into Rx                 [2 bytes]
 *   HLT                – halt                              [1 byte ]
 *   DB   "string"      – embed null-terminated string data
 *
 * Syntax notes:
 *   Labels end with ':' and may appear on the same line as an instruction.
 *   Comments begin with ';' and extend to end of line.
 *   Immediates may be decimal or 0x-prefixed hex.
 */

#include <ctype.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_LABELS 256

typedef struct {
    char     name[64];
    uint16_t addr;
} Label;

static Label  labels[MAX_LABELS];
static int    label_count = 0;
static int get_reg(const char *s)
{
    if (!s) return 0;
    if (strstr(s, "R0")) return 0;
    if (strstr(s, "R1")) return 1;
    if (strstr(s, "R2")) return 2;
    if (strstr(s, "R3")) return 3;
    return 0;
}
static uint16_t resolve(const char *token)
{
    for (int i = 0; i < label_count; i++)
        if (strcmp(labels[i].name, token) == 0)
            return labels[i].addr;
    return (uint16_t)strtol(token, NULL, 0);
}
static void write16(uint8_t *buf, uint16_t v)
{
    buf[0] = v & 0xFF;
    buf[1] = (v >> 8) & 0xFF;
}
static char *trim(char *p)
{
    while (isspace((unsigned char)*p)) p++;
    if (*p == '\0' || *p == ';') return NULL;
    char *c = strchr(p, ';');
    if (c) *c = '\0';
    return p;
}
static int try_label(char **pp, int pc)
{
    char *col = strchr(*pp, ':');
    if (!col) return 0;
    if (label_count >= MAX_LABELS) {
        fprintf(stderr, "[sasm] too many labels (max %d)\n", MAX_LABELS);
        exit(1);
    }
    size_t len = (size_t)(col - *pp);
    if (len >= sizeof(labels[0].name)) len = sizeof(labels[0].name) - 1;
    memcpy(labels[label_count].name, *pp, len);
    labels[label_count].name[len] = '\0';
    labels[label_count].addr = (uint16_t)pc;
    label_count++;
    *pp = col + 1;
    while (isspace((unsigned char)**pp)) (*pp)++;
    return 1;
}

static int instruction_size(const char *cmd)
{
    if (!strcmp(cmd, "SET") || !strcmp(cmd, "JZ"))  return 4;
    if (!strcmp(cmd, "JMP")  || !strcmp(cmd, "LD")  ||
        !strcmp(cmd, "ST")   || !strcmp(cmd, "ADD") ||
        !strcmp(cmd, "SUB")  || !strcmp(cmd, "MUL") ||
        !strcmp(cmd, "DIV")  || !strcmp(cmd, "CMP") ||
        !strcmp(cmd, "AND")  || !strcmp(cmd, "OR")  ||
        !strcmp(cmd, "XOR")  || !strcmp(cmd, "CALL"))
        return 3;
    if (!strcmp(cmd, "OUT")  || !strcmp(cmd, "IN")  ||
        !strcmp(cmd, "NOT")  || !strcmp(cmd, "SHL") ||
        !strcmp(cmd, "SHR")  || !strcmp(cmd, "PUSH")||
        !strcmp(cmd, "POP"))
        return 2;
    if (!strcmp(cmd, "HLT") || !strcmp(cmd, "RET")) return 1;
    return 0;
}

int main(int argc, char **argv)
{
    if (argc < 3) {
        fprintf(stderr, "Usage: %s <source.asm> <output.bin>\n", argv[0]);
        return 1;
    }

    FILE *src = fopen(argv[1], "r");
    if (!src) { perror("fopen source"); return 1; }

    uint8_t bin[1 << 16];
    memset(bin, 0, sizeof(bin));

    char line[256];
    char cmd[64], a1[64], a2[64];
    int  pc = 0;

    while (fgets(line, sizeof(line), src)) {
        char *p = trim(line);
        if (!p) continue;

        try_label(&p, pc);   

        if (sscanf(p, "%63s", cmd) != 1) continue;

        if (!strcmp(cmd, "DB")) {
            char *s = strchr(p, '"');
            if (s) { s++; while (*s && *s != '"') { pc++; s++; } pc++; }
        } else {
            pc += instruction_size(cmd);
        }
    }

    rewind(src);
    pc = 0;

    while (fgets(line, sizeof(line), src)) {
        char *p = trim(line);
        if (!p) continue;

        try_label(&p, pc);   

        a1[0] = a2[0] = '\0';
        if (sscanf(p, "%63s %63[^, ] , %63s", cmd, a1, a2) < 1) continue;
        { char *e = a1 + strlen(a1) - 1; while (e >= a1 && isspace((unsigned char)*e)) *e-- = '\0'; }
        if (!strcmp(cmd, "SET")) {
            bin[pc++] = 0x10;
            bin[pc++] = (uint8_t)get_reg(a1);
            write16(&bin[pc], resolve(a2));  pc += 2;

        } else if (!strcmp(cmd, "LD")) {
            bin[pc++] = 0x11;
            bin[pc++] = (uint8_t)get_reg(a1);
            bin[pc++] = (uint8_t)get_reg(a2);

        } else if (!strcmp(cmd, "ST")) {
            bin[pc++] = 0x12;
            bin[pc++] = (uint8_t)get_reg(a1);
            bin[pc++] = (uint8_t)get_reg(a2);

        } else if (!strcmp(cmd, "ADD")) {
            bin[pc++] = 0x20;
            bin[pc++] = (uint8_t)get_reg(a1);
            bin[pc++] = (uint8_t)get_reg(a2);

        } else if (!strcmp(cmd, "SUB")) {
            bin[pc++] = 0x21;
            bin[pc++] = (uint8_t)get_reg(a1);
            bin[pc++] = (uint8_t)get_reg(a2);

        } else if (!strcmp(cmd, "MUL")) {
            bin[pc++] = 0x22;
            bin[pc++] = (uint8_t)get_reg(a1);
            bin[pc++] = (uint8_t)get_reg(a2);

        } else if (!strcmp(cmd, "DIV")) {
            bin[pc++] = 0x23;
            bin[pc++] = (uint8_t)get_reg(a1);
            bin[pc++] = (uint8_t)get_reg(a2);

        } else if (!strcmp(cmd, "CMP")) {
            bin[pc++] = 0x24;
            bin[pc++] = (uint8_t)get_reg(a1);
            bin[pc++] = (uint8_t)get_reg(a2);

        } else if (!strcmp(cmd, "AND")) {
            bin[pc++] = 0x70;
            bin[pc++] = (uint8_t)get_reg(a1);
            bin[pc++] = (uint8_t)get_reg(a2);

        } else if (!strcmp(cmd, "OR")) {
            bin[pc++] = 0x71;
            bin[pc++] = (uint8_t)get_reg(a1);
            bin[pc++] = (uint8_t)get_reg(a2);

        } else if (!strcmp(cmd, "XOR")) {
            bin[pc++] = 0x72;
            bin[pc++] = (uint8_t)get_reg(a1);
            bin[pc++] = (uint8_t)get_reg(a2);

        } else if (!strcmp(cmd, "NOT")) {
            bin[pc++] = 0x73;
            bin[pc++] = (uint8_t)get_reg(a1);

        } else if (!strcmp(cmd, "SHL")) {
            bin[pc++] = 0x80;
            bin[pc++] = (uint8_t)get_reg(a1);

        } else if (!strcmp(cmd, "SHR")) {
            bin[pc++] = 0x81;
            bin[pc++] = (uint8_t)get_reg(a1);

        } else if (!strcmp(cmd, "PUSH")) {
            bin[pc++] = 0x40;
            bin[pc++] = (uint8_t)get_reg(a1);

        } else if (!strcmp(cmd, "POP")) {
            bin[pc++] = 0x41;
            bin[pc++] = (uint8_t)get_reg(a1);

        } else if (!strcmp(cmd, "CALL")) {
            bin[pc++] = 0x50;
            write16(&bin[pc], resolve(a1));  pc += 2;

        } else if (!strcmp(cmd, "RET")) {
            bin[pc++] = 0x51;

        } else if (!strcmp(cmd, "JMP")) {
            bin[pc++] = 0x30;
            write16(&bin[pc], resolve(a1));  pc += 2;

        } else if (!strcmp(cmd, "JZ")) {
            bin[pc++] = 0x31;
            bin[pc++] = (uint8_t)get_reg(a1);
            write16(&bin[pc], resolve(a2));  pc += 2;

        } else if (!strcmp(cmd, "OUT")) {
            bin[pc++] = 0x60;
            bin[pc++] = (uint8_t)get_reg(a1);

        } else if (!strcmp(cmd, "IN")) {
            bin[pc++] = 0x61;
            bin[pc++] = (uint8_t)get_reg(a1);

        } else if (!strcmp(cmd, "HLT")) {
            bin[pc++] = 0xFF;

        } else if (!strcmp(cmd, "DB")) {
            char *s = strchr(p, '"');
            if (s) {
                s++;
                while (*s && *s != '"') bin[pc++] = (uint8_t)*s++;
                bin[pc++] = 0;  
            }
        }
    }

    fclose(src);

    FILE *out = fopen(argv[2], "wb");
    if (!out) { perror("fopen output"); return 1; }
    fwrite(bin, 1, (size_t)pc, out);
    fclose(out);

    printf("[sasm] wrote %d byte(s) to %s\n", pc, argv[2]);
    return 0;
}