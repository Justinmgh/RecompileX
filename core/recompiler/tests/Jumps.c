#include <setjmp.h>
#include <stdint.h>

#define TEST

static jmp_buf rx_jump_buffer;
static sigjmp_buf rx_jump_signal_buffer;

__attribute__((noinline)) static void rx_jump_out(int value) {
    longjmp(rx_jump_buffer, value);
}

__attribute__((noinline)) static uint64_t rx_jump_dive(uint64_t depth, uint64_t value) {
    if (depth == 0) rx_jump_out((int)value);
    return rx_jump_dive(depth - 1, value) * 3 + depth;
}

TEST uint64_t rx_jump_basic(uint64_t a, uint64_t b, uint64_t c) {
    volatile uint64_t rounds = 0;
    volatile uint64_t total = c;
    const int result = setjmp(rx_jump_buffer);
    total = total * 31 + (uint64_t)(unsigned)result;
    if (rounds < (a % 5) + 1) {
        rounds = rounds + 1;
        rx_jump_dive(b % 7, rounds + 1);
    }
    return total + rounds * 1000;
}

TEST uint64_t rx_jump_zero(uint64_t a, uint64_t b, uint64_t c) {
    volatile int seen = 0;
    const int result = setjmp(rx_jump_buffer);
    if (!seen) {
        seen = 1;
        longjmp(rx_jump_buffer, 0);
    }
    return a + b * 3 + c * 5 + (uint64_t)(unsigned)result * 7;
}

TEST uint64_t rx_jump_saved(uint64_t a, uint64_t b, uint64_t c) {
    const uint64_t x = a * 7 + b;
    const uint64_t y = b ^ (c << 3);
    const uint64_t z = c + 13 + (a >> 5);
    const int result = setjmp(rx_jump_buffer);
    if (result == 0) rx_jump_dive(a % 4, 5 + (b & 3));
    return x * 3 + y * 5 + z * 7 + (uint64_t)(unsigned)result;
}

__attribute__((noinline)) static void rx_jump_signal_out(int value) {
    siglongjmp(rx_jump_signal_buffer, value);
}

TEST uint64_t rx_jump_signal(uint64_t a, uint64_t b, uint64_t c) {
    volatile uint64_t count = 0;
    const int result = sigsetjmp(rx_jump_signal_buffer, (int)(a & 1));
    count = count + (uint64_t)(unsigned)result;
    if (count < 10 + (b % 5)) rx_jump_signal_out((int)(c % 3) + 1);
    return count;
}
