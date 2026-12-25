#include "translate/python_random.h"

#include <bit>
#include <cassert>

namespace translate {

PythonRandom::PythonRandom(std::uint32_t seed)
{
    // init_genrand(19650218) and init_by_array with the key [seed], as
    // random_seed in CPython's _randommodule.c.
    state[0] = 19'650'218U;
    for (std::size_t i = 1; i != N; ++i) {
        state[i] = 1'812'433'253U * (state[i - 1] ^ (state[i - 1] >> 30)) +
                   static_cast<std::uint32_t>(i);
    }
    std::size_t i = 1;
    for (std::size_t k = N; k != 0; --k) {
        state[i] =
            (state[i] ^ ((state[i - 1] ^ (state[i - 1] >> 30)) * 1'664'525U)) +
            seed;
        if (++i >= N) {
            state[0] = state[N - 1];
            i = 1;
        }
    }
    for (std::size_t k = N - 1; k != 0; --k) {
        state[i] = (state[i] ^
                    ((state[i - 1] ^ (state[i - 1] >> 30)) * 1'566'083'941U)) -
                   static_cast<std::uint32_t>(i);
        if (++i >= N) {
            state[0] = state[N - 1];
            i = 1;
        }
    }
    state[0] = 0x80000000U;
}

std::uint32_t PythonRandom::next()
{
    constexpr std::size_t M = 397;
    constexpr std::uint32_t MATRIX_A = 0x9908b0dfU;
    constexpr std::uint32_t UPPER_MASK = 0x80000000U;
    constexpr std::uint32_t LOWER_MASK = 0x7fffffffU;

    if (index >= N) {
        for (std::size_t k = 0; k != N; ++k) {
            const std::uint32_t y =
                (state[k] & UPPER_MASK) | (state[(k + 1) % N] & LOWER_MASK);
            state[k] =
                state[(k + M) % N] ^ (y >> 1) ^ ((y & 1U) != 0 ? MATRIX_A : 0U);
        }
        index = 0;
    }

    std::uint32_t y = state[index++];
    y ^= y >> 11;
    y ^= (y << 7) & 0x9d2c5680U;
    y ^= (y << 15) & 0xefc60000U;
    y ^= y >> 18;
    return y;
}

std::size_t PythonRandom::randrange(std::size_t stop)
{
    // As _randbelow_with_getrandbits: draw bit_length(stop) bits until the
    // number is below stop.
    assert(0 < stop && stop < std::size_t{1} << 32);
    const int bits = std::bit_width(stop);
    for (;;) {
        const std::size_t value = next() >> (32 - bits);
        if (value < stop) {
            return value;
        }
    }
}

} // namespace translate
