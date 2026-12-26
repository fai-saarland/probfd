#include <gtest/gtest.h>

#include "translate/common/rational.h"

#include <cstdint>
#include <limits>
#include <stdexcept>
#include <string>

using translate::common::Rational;
using translate::common::RationalOverflow;

namespace {

constexpr std::int64_t MAX = std::numeric_limits<std::int64_t>::max();
constexpr std::int64_t MIN = std::numeric_limits<std::int64_t>::min();

std::string parse(const std::string& text)
{
    return Rational::parse(text).to_string();
}

} // namespace

TEST(TranslateRationalTests, test_lowest_terms)
{
    EXPECT_EQ(Rational(2, 4).to_string(), "1/2");
    EXPECT_EQ(Rational(-6, -4).to_string(), "3/2");
    EXPECT_EQ(Rational(3, -6).to_string(), "-1/2");
    EXPECT_EQ(Rational(0, -5).to_string(), "0");
    EXPECT_EQ(Rational(7).to_string(), "7");
    EXPECT_EQ(Rational(MIN, MIN).to_string(), "1");
    EXPECT_THROW(Rational(1, 0), std::domain_error);
}

// The expected results are those of fractions.Fraction in Python.
TEST(TranslateRationalTests, test_parse_like_python)
{
    EXPECT_EQ(parse("3"), "3");
    EXPECT_EQ(parse("-3"), "-3");
    EXPECT_EQ(parse("+1/3"), "1/3");
    EXPECT_EQ(parse(" 2/4 "), "1/2");
    EXPECT_EQ(parse("0.25"), "1/4");
    EXPECT_EQ(parse("-1.5e-3"), "-3/2000");
    EXPECT_EQ(parse("1e3"), "1000");
    EXPECT_EQ(parse(".5"), "1/2");
    EXPECT_EQ(parse("5."), "5");
    EXPECT_EQ(parse("1_000"), "1000");
    EXPECT_EQ(parse("0.1"), "1/10");
    EXPECT_THROW(Rational::parse("1/0"), std::domain_error);
}

TEST(TranslateRationalTests, test_invalid_literals)
{
    for (const char* text :
         {"6/-3", "1.5/2", ".", "e5", "1__0", "1/2.0", "abc", "", "1e"}) {
        try {
            Rational::parse(text);
            ADD_FAILURE() << "Expected an error for '" << text << "'";
        } catch (const std::invalid_argument& e) {
            EXPECT_EQ(
                std::string(e.what()),
                std::string("Invalid literal for Fraction: '") + text + "'");
        }
    }
}

TEST(TranslateRationalTests, test_arithmetic)
{
    EXPECT_EQ(Rational(1, 3) + Rational(1, 6), Rational(1, 2));
    EXPECT_EQ(Rational(2, 3) * Rational(3, 4), Rational(1, 2));
    EXPECT_EQ(Rational(1, 2) / Rational(1, 4), Rational(2));
    EXPECT_EQ(Rational(1, 3) - Rational(1, 2), Rational(-1, 6));
    EXPECT_EQ(-Rational(1, 3), Rational(-1, 3));
    EXPECT_THROW(Rational(1) / Rational(0), std::domain_error);

    Rational sum;
    for (int i = 0; i != 10; ++i) {
        sum += Rational(1, 10);
    }
    EXPECT_EQ(sum, Rational(1));
}

TEST(TranslateRationalTests, test_addition_with_equal_denominators)
{
    EXPECT_EQ((Rational(2) + Rational(3)).to_string(), "5");
    EXPECT_EQ((Rational(-2) + Rational(2)).to_string(), "0");
    EXPECT_EQ((Rational(1, 4) + Rational(1, 4)).to_string(), "1/2");
    EXPECT_EQ((Rational(1, 3) + Rational(2, 3)).to_string(), "1");
    EXPECT_EQ((Rational(-1, 3) + Rational(1, 3)).to_string(), "0");
    EXPECT_EQ((Rational(-1, 6) + Rational(-1, 6)).to_string(), "-1/3");
    EXPECT_EQ((Rational(MIN) + Rational(MAX)).to_string(), "-1");
    EXPECT_THROW(Rational(MIN) + Rational(-1), RationalOverflow);
    EXPECT_THROW(Rational(MAX, 3) + Rational(1, 3), RationalOverflow);
}

TEST(TranslateRationalTests, test_cancellation_avoids_overflow)
{
    // The products of the numerators and denominators do not fit, but the
    // results do.
    EXPECT_EQ(Rational(MAX, 3) * Rational(3, MAX), Rational(1));
    EXPECT_EQ(
        Rational(1, MAX - 1) + Rational(1, MAX - 1),
        Rational(2, MAX - 1));
}

TEST(TranslateRationalTests, test_overflow)
{
    EXPECT_THROW(Rational(MAX) + Rational(1), RationalOverflow);
    EXPECT_THROW(Rational(MAX) * Rational(2), RationalOverflow);
    EXPECT_THROW(-Rational(MIN), RationalOverflow);
    EXPECT_THROW(Rational(MIN, -1), RationalOverflow);
    EXPECT_THROW(Rational(1, MAX) + Rational(1, MAX - 1), RationalOverflow);
    EXPECT_THROW(Rational::parse("1e19"), RationalOverflow);
}

TEST(TranslateRationalTests, test_exact_comparison)
{
    EXPECT_LT(Rational(1, 3), Rational(1, 2));
    EXPECT_GT(Rational(-1, 3), Rational(-1, 2));
    EXPECT_EQ(Rational(2, 4) <=> Rational(1, 2), std::strong_ordering::equal);

    // The cross products do not fit, but the comparison is still exact.
    EXPECT_LT(Rational(MAX - 2, MAX - 1), Rational(MAX - 1, MAX));
    EXPECT_LT(Rational(MIN, 3), Rational(MIN + 1, 3));
    EXPECT_GT(Rational(MIN + 1, MAX), Rational(MIN, MAX));
}
