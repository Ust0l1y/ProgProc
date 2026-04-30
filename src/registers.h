#ifndef REGISTERS_H
#define REGISTERS_H

#include <stdint.h>

#define ZF 0x01
#define NF 0x02
#define CF 0x04

typedef struct {
    uint16_t r[4];      
    uint16_t pc;        
    uint16_t sp;        
    uint8_t  flg;       
    uint8_t  m[1 << 16]; 
} CPU;

extern CPU cpu;

#endif /* REGISTERS_H */