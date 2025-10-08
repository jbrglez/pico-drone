#ifndef MY_MATH_C
#define MY_MATH_C

#include "my_types.h"
#include "hardware.h"


internal u64 multiply_u32_to_u64(u32 a, u32 b) {
    u32 a_lo = a & 0xFFFF;
    u32 b_lo = b & 0xFFFF;
    u32 a_hi = (a>>16) & 0xFFFF;
    u32 b_hi = (b>>16) & 0xFFFF;

    u64 x = (u64)(a_lo * b_lo);
    u64 y = (u64)(a_lo * b_hi) << 16;
    u64 z = (u64)(a_hi * b_lo) << 16;
    u64 w = (u64)(a_hi * b_hi) << 32;

    return x + y + z + w;
}



internal u64 multiply_u64(u64 a, u64 b) {
    u32 a_lo = a & 0xFFFFFFFF;
    u32 b_lo = b & 0xFFFFFFFF;
    u32 a_hi = a >> 32;
    u32 b_hi = b >> 32;

    u64 x = multiply_u32_to_u64(a_lo, b_lo);
    u64 y = multiply_u32_to_u64(a_hi, b_lo) << 32;
    u64 z = multiply_u32_to_u64(a_lo, b_hi) << 32;
    // Everything from (a_hi * b_hi) overflows.

    return x + y + z;
}


internal i64 multiply_i32_to_i64(i32 a, i32 b) {
    i32 sign = 0;
    if (a < 0) { sign ^= 1; a = -a; }
    if (b < 0) { sign ^= 1; b = -b; }

    i64 p = (i64)multiply_u32_to_u64((u32)a, (u32)b);

    return (sign) ? -p : p;
}


// CHECK: why does this seem to work correctly? (Need a proof)
//
// internal i64 multiply_i64(i64 a, i64 b) {
//     return (i64)multiply_u64((u64)a, (u64)b);
// }

internal i64 multiply_i64(i64 a, i64 b) {
    i32 sign = 0;
    if (a < 0) { sign ^= 1; a = -a; }
    if (b < 0) { sign ^= 1; b = -b; }

    i64 p = (i64)multiply_u64((u64)a, (u64)b);

    return (sign) ? -p : p;
}


internal u32 divide_u32(u32 a, u32 b, u32 *rem) {
    if (b == 0) {
        return ~(u32)0;
    }
    sio_hw->div_udivisor = b;
    sio_hw->div_udividend = a;
    while(!(sio_hw->div_csr & SIO_DIV_CSR_READY));
    if (rem != 0) {
        *rem = sio_hw->div_remainder;
    }
    return sio_hw->div_quotient;
}


internal i32 divide_i32(i32 a, i32 b, i32 *rem) {
    if (b == 0) {
        return ~(u32)0;
    }
    sio_hw->div_sdivisor = b;
    sio_hw->div_sdividend = a;
    while(!(sio_hw->div_csr & SIO_DIV_CSR_READY));
    if (rem != 0) {
        *rem = sio_hw->div_remainder;
    }
    return sio_hw->div_quotient;
}


internal u32 nlz(u32 x) {
    if (x == 0) return 32;

    i32 n = 1;
    if ((x >> 16) == 0) { n += 16; x = x << 16; }
    if ((x >> 24) == 0) { n +=  8; x = x <<  8; }
    if ((x >> 28) == 0) { n +=  4; x = x <<  4; }
    if ((x >> 30) == 0) { n +=  2; x = x <<  2; }
    n -= (x >> 31);

    return n;
}


internal u32 nlz_u64(u64 x) {
    if (x == 0) return 32;

    u32 n = 1;
    if ((x >> 32) == 0) { n += 32; x <<= 32; }
    if ((x >> 48) == 0) { n += 16; x <<= 16; }
    if ((x >> 56) == 0) { n +=  8; x <<=  8; }
    if ((x >> 60) == 0) { n +=  4; x <<=  4; }
    if ((x >> 62) == 0) { n +=  2; x <<=  2; }
    n -= (x >> 63);

    return n;
}


internal u64 divide_u64(u64 a, u64 b, u64 *rem) {
    if (b == 0) {
        return ~(u64)0;
    }

    u64 q = 0;
    u64 r = 0;

    u32 leading_zeros = nlz_u64(a);

    for (i32 i = 64 - leading_zeros - 1; i >= 0; i--) {
        r <<= 1;
        r |= (a >> i) & 1;
        if (r >= b) {
            r -= b;
            q |= 1ul << i;
        }
    }

    if (rem != 0) {
        *rem = r;
    }

    return q;
}


internal i64 divide_i64(i64 a, i64 b, i64 *rem) {
    i32 sign = 0;
    if (a < 0) { sign ^= 1; a = -a; }
    if (b < 0) { sign ^= 1; b = -b; }
    i64 r;
    i64 q = (i64)divide_u64((u64)a, (u64)b, (u64 *)&r);

    if (rem != 0) {
        *rem = (a < 0) ? -r : r;
    }
    return (sign) ? -q : q;
}



#define DECIMAL_BITS 16u
#define DECMIAL_BITS_MASK ((1u<<DECIMAL_BITS) - 1)
#define FIX_32(a, b)    (fix32)((a >= 0) ? \
                            (((a) << DECIMAL_BITS) + (b)) : \
                             ((a) << DECIMAL_BITS) - (b))

internal fix32 fix32_from_i32(i32 x) {
    return (fix32)(x << DECIMAL_BITS);
}


internal fix32 fix32_from_i16(i16 x) {
    return (fix32)(((i32)x) << DECIMAL_BITS);
}


internal fix32 multiply_fix32(fix32 a, fix32 b) {
    i32 a_32 = (i32)a;
    i32 b_32 = (i32)b;
    // return (fix32)((multiply_i64(a,b)) >> DECIMAL_BITS);
    return (fix32)(multiply_i32_to_i64(a,b) >> DECIMAL_BITS);
}


internal fix32 divide_fix32(fix32 a, fix32 b) {
    return (fix32)divide_i64((i64)a << DECIMAL_BITS, (i64)b, 0);
}


internal fix32 divide_i32_to_fix32(i32 a, i32 b) {
    return (fix32)divide_i64((i64)a << DECIMAL_BITS, (i64)b, 0);
}


internal fix32 divide_i16_to_fix32(i16 a, i32 b) {
    return (fix32)divide_i32((i32)a << DECIMAL_BITS, (i32)b, 0);
}


internal fix32 divide_fix32_with_i32(fix32 a, i32 b) {
    return (fix32)divide_i32((i32)a, b, 0);
}


internal fix32 sqrt_inv(fix32 x) {
    // Calculated with with
    // [ hex(int(0x10000/math.sqrt(2**(15 - i + 0.5)))) for i in range(32) ]
    static fix32 y0[32] = {
        // 0x00000130,
        // NOTE: idx = 0 -> +/- bit (sign bit), negative number
        0x0,        0x000001ae, 0x00000260, 0x0000035d,
        0x000004c1, 0x000006ba, 0x00000983, 0x00000d74,
        0x00001306, 0x00001ae8, 0x0000260d, 0x000035d1,
        0x00004c1b, 0x00006ba2, 0x00009837, 0x0000d744,
        0x0001306f, 0x0001ae89, 0x000260df, 0x00035d13,
        0x0004c1bf, 0x0006ba27, 0x0009837f, 0x000d744f,
        0x001306fe, 0x001ae89f, 0x00260dfc, 0x0035d13f,
        0x004c1bf8, 0x006ba27e, 0x009837f0, 0x00d744fc,
    };

    u32 idx = nlz(x);
    fix32 yc = y0[idx];

    fix32 three = fix32_from_i32(3);

    for (i32 i = 0; i < 4; i++) {
        // fix32 yn = multiply_fix32(yc, (three - multiply_fix32(x, multiply_fix32(yc, yc)))) >> 1;
        fix32 yn = multiply_fix32(yc, (three - multiply_fix32(yc, multiply_fix32(yc, x)))) >> 1;
        yc = yn;
    }

    return yc;
}


internal fix32 cos_fast(fix32 x) {
    #define NUM_TERMS_COS 10

    fix32 one = fix32_from_i32(1);
    fix32 res = one;
    fix32 term_N = one;

    fix32 x_sq = multiply_fix32(x, x);

    for (i32 i = 1; i < NUM_TERMS_COS; i++) {
        term_N = divide_fix32_with_i32(multiply_fix32(term_N, -x_sq), (2*i) * (2*i - 1));
        res += term_N;
    }

    return res;
}


internal fix32 cos(fix32 x) {
    fix32 pi = divide_i32_to_fix32(314159265, 100000000);
    fix32 two_pi = divide_i32_to_fix32(314159265, 50000000);

    if ((pi < x)) {
        i32 N = divide_i32(x + pi, two_pi, 0);
        x -= N * two_pi;
    } else if ((x < -pi)) {
        i32 N = divide_i32(x - pi, two_pi, 0);
        x -= N * two_pi;
    }

    return cos_fast(x);
}


internal fix32 sin_fast(fix32 x) {
    #define NUM_TERMS_COS 10

    fix32 one = fix32_from_i32(1);
    fix32 res = x;
    fix32 term_N = x;

    fix32 minus_x_sq = -multiply_fix32(x, x);

    for (i32 i = 1; i < NUM_TERMS_COS; i++) {
        term_N = divide_fix32_with_i32(multiply_fix32(term_N, minus_x_sq), (2*i) * (2*i + 1));
        res += term_N;
    }

    return res;
}


internal fix32 sin(fix32 x) {
    fix32 pi = divide_i32_to_fix32(314159265, 100000000);
    fix32 two_pi = divide_i32_to_fix32(314159265, 50000000);

    if ((pi < x)) {
        i32 N = divide_i32(x + pi, two_pi, 0);
        x -= N * two_pi;
    } else if ((x < -pi)) {
        i32 N = divide_i32(x - pi, two_pi, 0);
        x -= N * two_pi;
    }

    return sin_fast(x);
}


internal fix32 atan(fix32 x) {
    fix32 one = fix32_from_i32(1);
    fix32 x_sq = multiply_fix32(x, x);

    fix32 res;

    fix32 lim = divide_i32_to_fix32(120, 100);

    #define NUM_TERMS 12

    if ((-lim < x) && (x < lim)) {
        fix32 s_sq = divide_fix32(x_sq, one + x_sq);
        fix32 x_term_N = divide_fix32(x, one + x_sq);
        fix32 c_term_N = one;

        res = x_term_N;

        for (i32 i = 1; i < 12; i++) {
            c_term_N = multiply_fix32(c_term_N, divide_i16_to_fix32(2*i, 2*i + 1));
            x_term_N = multiply_fix32(x_term_N, s_sq);
            res += multiply_fix32(c_term_N, x_term_N);
        }
    }
    else {
        fix32 pi_half = divide_i32_to_fix32(314159265, 200000000);
        fix32 x_term_N = x;
        i32 c_term_N = -1;

        if (x > 0) {
            res = pi_half;
        } else {
            res = -pi_half;
        }

        for (i32 i = 0; i < NUM_TERMS; i++) {
            c_term_N += 2;
            x_term_N = divide_fix32(x_term_N, x_sq);
            fix32 term_N = divide_fix32_with_i32(x_term_N, c_term_N);

            if ((i & 1) == 0) {
                res -= term_N;
            } else {
                res += term_N;
            }
        }
    }

    return res;
}


#endif
