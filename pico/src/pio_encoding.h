#ifndef PIO_ENCODING_C
#define PIO_ENCODING_C

#include "my_types.h"


typedef enum {
    OPCODE_JMP = 0,
    OPCODE_WAIT = 1,
    OPCODE_IN = 2,
    OPCODE_OUT = 3,
    OPCODE_PUSH = 4,
    OPCODE_PULL = 4,
    OPCODE_MOV = 5,
    OPCODE_IRQ = 6,
    OPCODE_SET = 7,
} pio_opcode_num;


enum pio_src_dest {
    pio_pins = 0u,
    pio_x = 1u,
    pio_y = 2u,
    pio_null = 3u,
    pio_pindirs = 4u,
    pio_exec_mov = 4u,
    pio_status = 5u,
    pio_pc = 5u,
    pio_isr = 6u,
    pio_osr = 7u,
    pio_exec_out = 7u,
};


typedef union {
    struct {
        union {
            struct { u8  addr : 5, cond : 3; } jmp;
            struct { u8 count : 5, dest : 3; } out;
            struct { u8  data : 5, dest : 3; } set;
            struct { u8 count : 5,  src : 3; } in;
            struct { u8   src : 3,   op : 2, dest : 3; } mov;
            struct { u8   idx : 5,  src : 2,  pol : 1; } wait;
            struct { u8   idx : 5, wait : 1,  clr : 1, zero : 1; } irq;
            struct { u8 zeros : 5,  blk : 1,  iff : 1, zero : 1; } push;
            struct { u8 zeros : 5,  blk : 1,  ife : 1,  one : 1; } pull;
        };
        u8 delay_side : 5;
        u8 opcode : 3;
    };
    u16 hex;
} pio_op_t;


typedef struct {
    i8 origin;
    i8 side_set;
    i8 side_set_opt;
    i8 side_set_pindirs;
    i8 length;
    i8 wrap_target;
    i8 wrap;
} pio_settings_t;


typedef struct {
    pio_settings_t settings;
    pio_op_t *instructions_hex;
} pio_program_t;



pio_op_t encode_jmp(u8 delay_side, u8 cond, u8 addr) {
    return (pio_op_t){
        .opcode = OPCODE_JMP,
        .delay_side = delay_side,
        .jmp = {
            .cond = cond,
            .addr = addr,
        },
    };
}


pio_op_t encode_wait(u8 delay_side, u8 pol, u8 src, u8 idx) {
    return (pio_op_t){
        .opcode = OPCODE_WAIT,
        .delay_side = delay_side,
        .wait = {
            .pol = pol,
            .src = src,
            .idx = idx,
        },
    };
}


pio_op_t encode_in(u8 delay_side, u8 src, u8 count) {
    return (pio_op_t){
        .opcode = OPCODE_IN,
        .delay_side = delay_side,
        .in = {
            .src = src,
            .count = count,
        },
    };
}


pio_op_t encode_out(u8 delay_side, u8 dest, u8 count) {
    return (pio_op_t){
        .opcode = OPCODE_OUT,
        .delay_side = delay_side,
        .out = {
            .dest = dest,
            .count = count,
        },
    };
}


pio_op_t encode_push(u8 delay_side, u8 iff, u8 blk) {
    return (pio_op_t){
        .opcode = OPCODE_PUSH,
        .delay_side = delay_side,
        .push = {
            .zero = 0,
            .iff = iff,
            .blk = blk,
            .zeros = 0,
        },
    };
}


pio_op_t encode_pull(u8 delay_side, u8 ife, u8 blk) {
    return (pio_op_t){
        .opcode = OPCODE_PULL,
        .delay_side = delay_side,
        .pull = {
            .one = 1,
            .ife = ife,
            .blk = blk,
            .zeros = 0,
        },
    };
}


pio_op_t encode_mov(u8 delay_side, u8 dest, u8 op, u8 src) {
    return (pio_op_t){
        .opcode = OPCODE_MOV,
        .delay_side = delay_side,
        .mov = {
            .dest = dest,
            .op = op,
            .src = src,
        },
    };
}


pio_op_t encode_irq(u8 delay_side, u8 clr, u8 wait, u8 idx) {
    return (pio_op_t){
        .opcode = OPCODE_IRQ,
        .delay_side = delay_side,
        .irq = {
            .zero = 0,
            .clr = clr,
            .wait = wait,
            .idx = idx,
        },
    };
}


pio_op_t encode_set(u8 delay_side, u8 dest, u8 data) {
    return (pio_op_t){
        .opcode = OPCODE_SET,
        .delay_side = delay_side,
        .set = {
            .dest = dest,
            .data = data,
        },
    };
}


#endif
