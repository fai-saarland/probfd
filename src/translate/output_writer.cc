#include "translate/output_writer.h"

namespace translate {

OutputWriter::OutputWriter(std::ostream& out)
    : out(out)
{
    buffer.reserve(FLUSH_SIZE + 1024);
}

OutputWriter::~OutputWriter()
{
    flush();
}

void OutputWriter::flush()
{
    out.write(buffer.data(), static_cast<std::streamsize>(buffer.size()));
    buffer.clear();
}

} // namespace translate
