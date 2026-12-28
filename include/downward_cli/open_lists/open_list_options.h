#ifndef DOWNWARD_PLUGINS_OPEN_LIST_FACTORY_H
#define DOWNWARD_PLUGINS_OPEN_LIST_FACTORY_H

#include "language/bindings/argument.h"

#include <tuple>

namespace downward::cli {

using OpenListArgs = std::tuple<bool>;

extern language::bindings::ArgumentGroup<std::tuple_size_v<OpenListArgs>>
get_open_list_arguments();

} // namespace downward::cli

#endif
