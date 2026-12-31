// What the C++ that translate.py and blocks.py make from the assembly needs of an x86 processor. The build includes this
// file in front of each C++ file that has blocks of inline assembly.
#pragma once

namespace x86 {

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef unsigned long long u64;
typedef signed char s8;
typedef short s16;
typedef int s32;
typedef long long s64;

// Memory as the assembly sees it: any address, any type
typedef u8 __attribute__((may_alias)) m8;
typedef u16 __attribute__((may_alias, aligned(1))) m16;
typedef u32 __attribute__((may_alias, aligned(1))) m32;
typedef float __attribute__((may_alias, aligned(1))) mf32;
typedef double __attribute__((may_alias, aligned(1))) mf64;
inline m8 &M8(u32 at) { return *(m8 *)at; }
inline m16 &M16(u32 at) { return *(m16 *)at; }
inline m32 &M32(u32 at) { return *(m32 *)at; }
inline mf32 &MF32(u32 at) { return *(mf32 *)at; }
inline mf64 &MF64(u32 at) { return *(mf64 *)at; }
template <class T>
inline u32 ADDRESS(T &variable) { return (u32)&variable; }

inline u32 rotate_left(u32 value, u32 bits) { return value << (bits & 31) | value >> (-bits & 31); }

// How the procedures of an assembly file hand over their registers
struct Registers {
    u32 eax, ebx, ecx, edx, esi, edi, ebp, esp;
};

// FISTP, for a processor that rounds to the nearest number: what does not fit becomes the smallest one.
inline u32 to_integer(double value) {
    return value > -2147483649.0 && value < 2147483648.0 ? (u32)(s32)__builtin_rint(value) : 0x80000000u;
}

// The floating point unit of the inline assembly. Its blocks leave numbers on the stack for the next block, and work
// with 24 bits that are rounded towards zero. They all ask for that first, so this has no other way to calculate.
struct Fpu {
    double numbers[8];
    u32 top;
    u16 control;

    void reset() {
        top = 0;
        control = 0x37F;
    }
    double &st(u32 index) { return numbers[(top + index) & 7]; }
    void push(double value) {
        --top;
        st(0) = value;
    }
    double pop() { return numbers[top++ & 7]; }

    void check() const {
        if ((control & 0xF00) != 0xC00) __builtin_trap();
    }
    // The exact result has at most 24 + 32 bits, or differs from every number with 24 bits before the 64th. A long
    // double shows both. A double can be rounded up to a number with 24 bits, which the last step corrects.
    double round(long double value) const {
        check();
        const double nearest = (double)value;
        u64 bits;
        __builtin_memcpy(&bits, &nearest, 8);
        bits &= ~0x1FFFFFFFull;
        double result;
        __builtin_memcpy(&result, &bits, 8);
        if (value < 0 ? result < value : result > value) {
            bits -= 0x20000000;
            __builtin_memcpy(&result, &bits, 8);
        }
        return result;
    }
    s32 to_integer(double value) const {
        check();
        return value > -2147483649.0 && value < 2147483648.0 ? (s32)value : (s32)0x80000000;
    }
    s16 to_short(double value) const {
        check();
        return value > -32769.0 && value < 32768.0 ? (s16)value : (s16)-32768;
    }
};
inline Fpu &the_fpu() {
    static Fpu fpu;
    return fpu;
}
template <class T>
inline void store_integer(const Fpu &fpu, T &to, double value) {
    static_assert(sizeof(T) == 2 || sizeof(T) == 4, "FISTP to a variable of another size");
    if (sizeof(T) == 2)
        M16(ADDRESS(to)) = fpu.to_short(value);
    else
        M32(ADDRESS(to)) = fpu.to_integer(value);
}

}  // namespace x86
