#ifndef LANGUAGE_PLUGINS_LITERAL_SUFFIXES_H
#define LANGUAGE_PLUGINS_LITERAL_SUFFIXES_H

namespace language::plugins {
class RawRegistry;

/*
  Inserts the literal suffixes of the global namespace that multiply an
  integer: _k and _K by 1000, _m and _M by one million, and _g and _G by one
  billion.
*/
void add_number_suffixes(RawRegistry& raw_registry);
} // namespace language::plugins

#endif
