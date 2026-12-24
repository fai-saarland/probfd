#ifndef TRANSLATE_PYTHON_RANDOM_H
#define TRANSLATE_PYTHON_RANDOM_H

#include <array>
#include <cstddef>
#include <cstdint>

namespace translate {

/*
  The Mersenne Twister of Python's random module, with its seeding and its
  randrange, so that random choices are the same as in the Python
  translator.
*/
class PythonRandom {
    static constexpr std::size_t N = 624;

    std::array<std::uint32_t, N> state;
    std::size_t index = N;

public:
    // As random.Random(seed).
    explicit PythonRandom(std::uint32_t seed);

    // As getrandbits(32).
    std::uint32_t next();

    // As randrange(stop) for 0 < stop < 2**32.
    std::size_t randrange(std::size_t stop);
};

} // namespace translate

#endif
