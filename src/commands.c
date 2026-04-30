#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include "registers.h"

#define ADDR16      ((uint16_t)(cpu.m[cpu.pc + 1] | (cpu.m[cpu.pc + 2] << 8)))
#define ADDR16_JZ   ((uint16_t)(cpu.m[cpu.pc + 2] | (cpu.m[cpu.pc + 3] << 8)))
#define R1          cpu.m[cpu.pc + 1]
#define R2          cpu.m[cpu.pc + 2]
static void upf(uint16_t v)
{
    cpu.flg = 0;
    if (v == 0)       cpu.flg |= ZF;
    if (v & 0x8000)   cpu.flg |= NF;
}
static void op_add(void)
{
    uint32_t res = (uint32_t)cpu.r[R1] + cpu.r[R2];
    cpu.flg = (res > 0xFFFF) ? CF : 0;
    cpu.r[R1] = (uint16_t)res;
    if (cpu.r[R1] == 0) cpu.flg |= ZF;
    cpu.pc += 3;
}
static void op_sub(void)
{
    uint32_t res = (uint32_t)cpu.r[R1] - cpu.r[R2];
    upf((uint16_t)res);
    if (res > 0xFFFF) cpu.flg |= CF;
    cpu.r[R1] = (uint16_t)res;
    cpu.pc += 3;
}
static void op_mul(void)
{
    uint32_t res = (uint32_t)cpu.r[R1] * cpu.r[R2];
    cpu.r[R1] = (uint16_t)res;
    cpu.flg = (res > 0xFFFF) ? CF : 0;
    upf(cpu.r[R1]);
    cpu.pc += 3;
}
static void op_div(void)
{
    if (cpu.r[R2] != 0) {
        cpu.r[0] = cpu.r[R1] / cpu.r[R2];  
        cpu.r[1] = cpu.r[R1] % cpu.r[R2];  
    }
    cpu.pc += 3;
}
static void op_cmp(void)
{
    uint32_t res = (uint32_t)cpu.r[R1] - cpu.r[R2];
    upf((uint16_t)res);
    cpu.pc += 3;
}
static void op_and(void) { cpu.r[R1] &= cpu.r[R2];  upf(cpu.r[R1]); cpu.pc += 3; }
static void op_or(void)  { cpu.r[R1] |= cpu.r[R2];  upf(cpu.r[R1]); cpu.pc += 3; }
static void op_xor(void) { cpu.r[R1] ^= cpu.r[R2];  upf(cpu.r[R1]); cpu.pc += 3; }
static void op_not(void) { cpu.r[R1]  = ~cpu.r[R1]; upf(cpu.r[R1]); cpu.pc += 2; }
static void op_shl(void) { cpu.r[R1] <<= 1;          upf(cpu.r[R1]); cpu.pc += 2; }
static void op_shr(void) { cpu.r[R1] >>= 1;          upf(cpu.r[R1]); cpu.pc += 2; }
static void op_set(void)
{
    uint8_t  reg = cpu.m[cpu.pc + 1];
    uint16_t imm = (uint16_t)(cpu.m[cpu.pc + 2] | (cpu.m[cpu.pc + 3] << 8));
    cpu.r[reg] = imm;
    cpu.pc += 4;
}
static void op_ld(void)
{
    uint8_t dst = cpu.m[cpu.pc + 1];
    uint8_t src = cpu.m[cpu.pc + 2];
    cpu.r[dst] = cpu.m[cpu.r[src]];
    cpu.pc += 3;
}
static void op_st(void)
{
    cpu.m[cpu.r[R1]] = (uint8_t)(cpu.r[R2] & 0xFF);
    cpu.pc += 3;
}
static void op_jmp(void)
{
    cpu.pc = ADDR16;
}
static void op_jz(void)
{
    uint8_t reg = cpu.m[cpu.pc + 1];
    if (cpu.r[reg] == 0)
        cpu.pc = ADDR16_JZ;
    else
        cpu.pc += 4;
}
static void op_call(void)
{
    uint16_t target  = ADDR16;
    uint16_t ret_adr = cpu.pc + 3;
    cpu.sp -= 2;
    cpu.m[cpu.sp]     = ret_adr & 0xFF;
    cpu.m[cpu.sp + 1] = (ret_adr >> 8) & 0xFF;
    cpu.pc = target;
}
static void op_ret(void)
{
    cpu.pc = (uint16_t)(cpu.m[cpu.sp] | (cpu.m[cpu.sp + 1] << 8));
    cpu.sp += 2;
}
static void op_push(void)
{
    cpu.sp -= 2;
    cpu.m[cpu.sp]     =  cpu.r[R1] & 0xFF;
    cpu.m[cpu.sp + 1] = (cpu.r[R1] >> 8) & 0xFF;
    cpu.pc += 2;
}
static void op_pop(void)
{
    cpu.r[R1] = (uint16_t)(cpu.m[cpu.sp] | (cpu.m[cpu.sp + 1] << 8));
    cpu.sp += 2;
    cpu.pc += 2;
}
static void op_out(void)
{
    putchar((char)(cpu.r[cpu.m[cpu.pc + 1]] & 0xFF));
    fflush(stdout);
    cpu.pc += 2;
}
static void op_in(void)
{
    int c = getchar();
    if (c == '\n') c = getchar();   
    cpu.r[cpu.m[cpu.pc + 1]] = (uint16_t)c;
    cpu.pc += 2;
}
static void op_hlt(void)
{
    cpu.pc = 0xFFFF;
}

void (*ops[256])(void) = {
    [0x10] = op_set,
    [0x11] = op_ld,
    [0x12] = op_st,
    [0x20] = op_add,
    [0x21] = op_sub,
    [0x22] = op_mul,
    [0x23] = op_div,
    [0x24] = op_cmp,
    [0x30] = op_jmp,
    [0x31] = op_jz,
    [0x40] = op_push,
    [0x41] = op_pop,
    [0x50] = op_call,
    [0x51] = op_ret,
    [0x60] = op_out,
    [0x61] = op_in,
    [0x70] = op_and,
    [0x71] = op_or,
    [0x72] = op_xor,
    [0x73] = op_not,
    [0x80] = op_shl,
    [0x81] = op_shr,
    [0xFF] = op_hlt,
};

void step(void)
{
    uint8_t opcode = cpu.m[cpu.pc];
    if (ops[opcode]) {
        ops[opcode]();
    } else {
        fprintf(stderr, "\n[FATAL] Unknown opcode 0x%02X at PC: 0x%04X\n",
                opcode, cpu.pc);
        exit(1);
    }
}