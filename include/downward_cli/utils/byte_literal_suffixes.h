#ifndef DOWNWARD_CLI_UTILS_BYTE_LITERAL_SUFFIXES_H
#define DOWNWARD_CLI_UTILS_BYTE_LITERAL_SUFFIXES_H

namespace language::plugins {
class RawRegistry;
}

namespace downward::cli::utils {

/*
  Adds the types of the byte sizes in downward/utils/byte_units.h, the lossless
  conversions between them, and the literal suffixes _B, _KB, _KiB, ..., _EiB
  in the namespace downward::byte_literals. An integer with a suffix gives the
  size represented by an integer, e.g. Megabytes for 10_MB, and a float gives
  the size represented by a floating-point number, e.g. FMegabytes for 1.5_MB.
*/
void add_byte_literal_suffixes(language::plugins::RawRegistry& raw_registry);

} // namespace downward::cli::utils

#endif
