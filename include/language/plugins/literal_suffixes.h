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

/*
  Inserts the literal suffixes of the global namespace for durations, which
  give the duration in seconds as a double, as expected by the time limits:
  _ms for milliseconds, _s for seconds, _min for minutes and _h for hours.
*/
void add_time_suffixes(RawRegistry& raw_registry);
} // namespace language::plugins

#endif
