#include "translate/common/rational.h"

#include <cctype>
#include <cstdint>
#include <format>
#include <limits>
#include <numeric>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>

namespace translate::common {

namespace {

constexpr std::int64_t MAX = std::numeric_limits<std::int64_t>::max();
constexpr std::int64_t MIN = std::numeric_limits<std::int64_t>::min();

[[noreturn]]
void overflow()
{
    throw RationalOverflow(
        "The result of a rational operation does not fit "
        "into 64 bits.");
}

std::int64_t checked_add(std::int64_t a, std::int64_t b)
{
    if ((b > 0 && a > MAX - b) || (b < 0 && a < MIN - b)) overflow();
    return a + b;
}

std::int64_t checked_negate(std::int64_t a)
{
    if (a == MIN) overflow();
    return -a;
}

std::int64_t checked_multiply(std::int64_t a, std::int64_t b)
{
    if (a > 0) {
        if (b > 0 ? a > MAX / b : b < MIN / a) overflow();
    } else if (a < 0) {
        if (b > 0 ? a < MIN / b : b < MAX / a) overflow();
    }
    return a * b;
}

// The greatest common divisor of the absolute values, which is positive
// unless both are zero. It is computed on unsigned absolute values, because the
// absolute value of the smallest int64 is not representable.
std::int64_t gcd(std::int64_t a, std::int64_t b)
{
    const auto absolute = [](std::int64_t value) {
        return value < 0 ? 0 - static_cast<std::uint64_t>(value)
                         : static_cast<std::uint64_t>(value);
    };
    const std::uint64_t divisor = std::gcd(absolute(a), absolute(b));
    if (divisor > static_cast<std::uint64_t>(MAX)) overflow();
    return static_cast<std::int64_t>(divisor);
}

// The floor of a / b for b > 0.
std::int64_t floor_divide(std::int64_t a, std::int64_t b)
{
    const std::int64_t quotient = a / b;
    return a % b < 0 ? quotient - 1 : quotient;
}

// The remainder of the floor division of a by b > 0, which is in [0, b).
std::int64_t floor_remainder(std::int64_t a, std::int64_t b)
{
    const std::int64_t remainder = a % b;
    return remainder < 0 ? remainder + b : remainder;
}

// Compares a / b with c / d for positive b and d, by their continued
// fractions, so that no product is computed.
std::strong_ordering
compare(std::int64_t a, std::int64_t b, std::int64_t c, std::int64_t d)
{
    while (true) {
        const std::int64_t q1 = floor_divide(a, b);
        const std::int64_t q2 = floor_divide(c, d);
        if (q1 != q2) return q1 <=> q2;

        // The remainders are computed without a product, which may overflow.
        const std::int64_t r1 = floor_remainder(a, b);
        const std::int64_t r2 = floor_remainder(c, d);
        if (r1 == 0 || r2 == 0) return r1 <=> r2;

        // r1 / b < r2 / d if and only if d / r2 < b / r1.
        a = d;
        c = b;
        b = r2;
        d = r1;
    }
}

// Reads digits that may be separated by single underscores and
// returns them without the underscores, or std::nullopt if there are none or
// an underscore is misplaced.
std::optional<std::string> read_digits(std::string_view text, std::size_t& pos)
{
    std::string digits;
    while (pos < text.size()) {
        if (std::isdigit(static_cast<unsigned char>(text[pos]))) {
            digits.push_back(text[pos++]);
        } else if (text[pos] == '_' && !digits.empty() &&
                   pos + 1 < text.size() &&
                   std::isdigit(static_cast<unsigned char>(text[pos + 1]))) {
            ++pos;
        } else {
            break;
        }
    }
    if (digits.empty()) return std::nullopt;
    return digits;
}

// The value of the digits, which must fit into 64 bits.
std::int64_t to_integer(std::string_view digits)
{
    std::int64_t value = 0;
    for (const char digit : digits) {
        value = checked_add(checked_multiply(value, 10), digit - '0');
    }
    return value;
}

std::int64_t power_of_ten(std::int64_t exponent)
{
    std::int64_t value = 1;
    for (std::int64_t i = 0; i != exponent; ++i) {
        value = checked_multiply(value, 10);
    }
    return value;
}

} // namespace

Rational::Rational(std::int64_t value)
    : numerator(value)
{
}

Rational::Rational(std::int64_t numerator, std::int64_t denominator)
{
    if (denominator == 0) {
        throw std::domain_error(std::format("Fraction({}, 0)", numerator));
    }

    if (numerator == 0) return;

    // The gcd of the smallest int64 with itself is not representable.
    if (numerator == denominator) {
        this->numerator = 1;
        return;
    }

    const std::int64_t divisor = gcd(numerator, denominator);
    numerator /= divisor;
    denominator /= divisor;
    if (denominator < 0) {
        numerator = checked_negate(numerator);
        denominator = checked_negate(denominator);
    }
    this->numerator = numerator;
    this->denominator = denominator;
}

Rational Rational::parse(std::string_view text)
{
    const auto invalid = [&] {
        return std::invalid_argument(
            std::format("Invalid literal for Fraction: '{}'", text));
    };

    std::size_t begin = 0;
    std::size_t end = text.size();
    while (begin < end && std::isspace(static_cast<unsigned char>(text[begin])))
        ++begin;
    while (end > begin &&
           std::isspace(static_cast<unsigned char>(text[end - 1])))
        --end;
    const std::string_view body = text.substr(begin, end - begin);

    std::size_t pos = 0;
    bool negative = false;
    if (pos < body.size() && (body[pos] == '+' || body[pos] == '-')) {
        negative = body[pos] == '-';
        ++pos;
    }

    const std::optional<std::string> integer_part = read_digits(body, pos);

    Rational value;
    if (integer_part && pos < body.size() && body[pos] == '/') {
        ++pos;
        const std::optional<std::string> denominator = read_digits(body, pos);
        if (!denominator || pos != body.size()) throw invalid();
        value = Rational(to_integer(*integer_part), to_integer(*denominator));
    } else {
        std::string fraction_part;
        if (pos < body.size() && body[pos] == '.') {
            ++pos;
            if (const auto digits = read_digits(body, pos)) {
                fraction_part = *digits;
            }
        }
        if (!integer_part && fraction_part.empty()) throw invalid();

        std::int64_t exponent = 0;
        if (pos < body.size() && (body[pos] == 'e' || body[pos] == 'E')) {
            ++pos;
            bool negative_exponent = false;
            if (pos < body.size() && (body[pos] == '+' || body[pos] == '-')) {
                negative_exponent = body[pos] == '-';
                ++pos;
            }
            const std::optional<std::string> digits = read_digits(body, pos);
            if (!digits) throw invalid();
            exponent = to_integer(*digits);
            if (negative_exponent) exponent = -exponent;
        }
        if (pos != body.size()) throw invalid();

        // The digits of the integer and the fraction part form the
        // numerator, which the exponent shifts.
        const std::int64_t digits = to_integer(
            std::format("{}{}", integer_part.value_or(""), fraction_part));
        exponent = checked_add(
            exponent,
            -static_cast<std::int64_t>(fraction_part.size()));
        value = exponent >= 0
                    ? Rational(checked_multiply(digits, power_of_ten(exponent)))
                    : Rational(digits, power_of_ten(-exponent));
    }

    return negative ? -value : value;
}

std::int64_t Rational::get_numerator() const
{
    return numerator;
}

std::int64_t Rational::get_denominator() const
{
    return denominator;
}

std::string Rational::to_string() const
{
    if (denominator == 1) return std::to_string(numerator);
    return std::format("{}/{}", numerator, denominator);
}

Rational Rational::operator-() const
{
    Rational result;
    result.numerator = checked_negate(numerator);
    result.denominator = denominator;
    return result;
}

Rational operator+(const Rational& left, const Rational& right)
{
    // Equal denominators, which include integers, need no common denominator.
    if (left.denominator == right.denominator) {
        const std::int64_t sum = checked_add(left.numerator, right.numerator);
        if (left.denominator == 1) return Rational(sum);
        return Rational(sum, left.denominator);
    }

    // a/b + c/d = (a * (d/g) + c * (b/g)) / (b/g * d) with g = gcd(b, d).
    const std::int64_t g = gcd(left.denominator, right.denominator);
    return Rational(
        checked_add(
            checked_multiply(left.numerator, right.denominator / g),
            checked_multiply(right.numerator, left.denominator / g)),
        checked_multiply(left.denominator / g, right.denominator));
}

Rational operator-(const Rational& left, const Rational& right)
{
    return left + -right;
}

Rational operator*(const Rational& left, const Rational& right)
{
    if (left.numerator == 0 || right.numerator == 0) return Rational();

    // Cancel before multiplying, so that only the result must fit.
    const std::int64_t g1 = gcd(left.numerator, right.denominator);
    const std::int64_t g2 = gcd(right.numerator, left.denominator);
    return Rational(
        checked_multiply(left.numerator / g1, right.numerator / g2),
        checked_multiply(left.denominator / g2, right.denominator / g1));
}

Rational operator/(const Rational& left, const Rational& right)
{
    if (right.numerator == 0) {
        throw std::domain_error(
            std::format("Fraction({}, 0)", left.to_string()));
    }
    return left * Rational(right.denominator, right.numerator);
}

Rational& Rational::operator+=(const Rational& other)
{
    return *this = *this + other;
}

Rational& Rational::operator-=(const Rational& other)
{
    return *this = *this - other;
}

Rational& Rational::operator*=(const Rational& other)
{
    return *this = *this * other;
}

Rational& Rational::operator/=(const Rational& other)
{
    return *this = *this / other;
}

std::strong_ordering operator<=>(const Rational& left, const Rational& right)
{
    return compare(
        left.numerator,
        left.denominator,
        right.numerator,
        right.denominator);
}

} // namespace translate::common
