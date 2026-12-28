#ifndef PROBFD_CLI_TASK_HEURISTIC_FACTORY_CATEGORY_H
#define PROBFD_CLI_TASK_HEURISTIC_FACTORY_CATEGORY_H

namespace language::plugins {
class Registry;
}

namespace probfd::cli {

void add_task_heuristic_factory_category(language::plugins::Registry& registry);

}

#endif