#ifndef TRANSLATE_OUTPUT_WRITER_H
#define TRANSLATE_OUTPUT_WRITER_H

#include <cstddef>
#include <format>
#include <iterator>
#include <ostream>
#include <string>
#include <utility>

namespace translate {

// Writes formatted text to a stream through a buffer. This is much faster
// than std::print, which checks for a terminal on every call. The buffer is
// written to the stream when it is full, by flush and on destruction.
class OutputWriter {
    // The size from which on the buffer is written to the stream.
    static constexpr std::size_t FLUSH_SIZE = 64 * 1024;

    std::ostream& out;
    std::string buffer;

public:
    explicit OutputWriter(std::ostream& out);

    OutputWriter(const OutputWriter&) = delete;

    OutputWriter& operator=(const OutputWriter&) = delete;

    ~OutputWriter();

    template <typename... Args>
    void print(std::format_string<Args...> fmt, Args&&... args)
    {
        std::format_to(
            std::back_inserter(buffer),
            fmt,
            std::forward<Args>(args)...);
        if (buffer.size() >= FLUSH_SIZE) flush();
    }

    template <typename... Args>
    void println(std::format_string<Args...> fmt, Args&&... args)
    {
        std::format_to(
            std::back_inserter(buffer),
            fmt,
            std::forward<Args>(args)...);
        buffer.push_back('\n');
        if (buffer.size() >= FLUSH_SIZE) flush();
    }

    // Writes the buffer to the stream.
    void flush();
};

} // namespace translate

#endif
