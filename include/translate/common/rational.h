#ifndef TRANSLATE_COMMON_RATIONAL_H
#define TRANSLATE_COMMON_RATIONAL_H

#include <compare>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <string_view>

namespace translate::common {

// Thrown if the result of an operation on rationals does not fit into 64 bits.
class RationalOverflow : public std::overflow_error {
public:
    using std::overflow_error::overflow_error;
};

/*
  An exact fraction, like fractions.Fraction in Python, but with a 64-bit
  numerator and denominator. It is in lowest terms and its denominator is
  positive. An operation whose result does not fit throws RationalOverflow, and
  a division by zero throws std::domain_error.
*/
class Rational {
    std::int64_t numerator = 0;
    std::int64_t denominator = 1;

public:
    constexpr Rational() = default;

    // The integer value.
    Rational(std::int64_t value);

    Rational(std::int64_t numerator, std::int64_t denominator);

    /*
      Parses the text as Python's Fraction(text) does: an optional sign
      followed by an integer, a fraction 'a/b' or a decimal number with an
      optional exponent, as in '-3', '1/3', '0.25' or '1e-3', surrounded by
      optional whitespace. Digits may be separated by single underscores.
      Throws std::invalid_argument if the text has another form.
    */
    static Rational parse(std::string_view text);

    std::int64_t get_numerator() const;

    std::int64_t get_denominator() const;

    // Formats the rational as str() of a Fraction does, e.g. '1/3' or '2'.
    std::string to_string() const;

    Rational operator-() const;

    friend Rational operator+(const Rational& left, const Rational& right);

    friend Rational operator-(const Rational& left, const Rational& right);

    friend Rational operator*(const Rational& left, const Rational& right);

    friend Rational operator/(const Rational& left, const Rational& right);

    Rational& operator+=(const Rational& other);

    Rational& operator-=(const Rational& other);

    Rational& operator*=(const Rational& other);

    Rational& operator/=(const Rational& other);

    friend bool
    operator==(const Rational& left, const Rational& right) = default;

    // The comparison is exact and cannot overflow.
    friend std::strong_ordering
    operator<=>(const Rational& left, const Rational& right);
};

} // namespace translate::common

#endif
