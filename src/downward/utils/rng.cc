#include "downward/utils/rng.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <random>

using namespace std;

namespace downward::utils {

namespace {
std::seed_seq get_default_seed()
{
    std::random_device rd;

    // Fill an array with enough random data to cover the 624-integer state
    std::array<std::uint32_t, std::mt19937::state_size> seed_data{};
    std::ranges::generate(seed_data, std::ref(rd));

    // Create a seed sequence and initialize the engine
    return std::seed_seq(seed_data.begin(), seed_data.end());
}
} // namespace

RandomNumberGenerator::RandomNumberGenerator()
    : RandomNumberGenerator(get_default_seed())
{
}

RandomNumberGenerator::RandomNumberGenerator(std::seed_seq&& seq)
    : rng(seq)
{
}

RandomNumberGenerator::RandomNumberGenerator(int seed_)
    : rng(seed_)
{
}

RandomNumberGenerator::~RandomNumberGenerator() = default;

void RandomNumberGenerator::seed(int seed)
{
    rng.seed(seed);
}
} // namespace downward::utils
