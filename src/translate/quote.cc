#include "translate/quote.h"

#include <format>

namespace translate {

std::string quote(std::string_view text)
{
    return std::format("'{}'", text);
}

} // namespace translate
