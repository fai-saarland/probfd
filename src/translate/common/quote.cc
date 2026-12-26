#include "translate/common/quote.h"

#include <format>

namespace translate::common {

std::string quote(std::string_view text)
{
    return std::format("'{}'", text);
}

} // namespace translate::common
