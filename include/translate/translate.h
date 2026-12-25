#ifndef TRANSLATE_TRANSLATE_H
#define TRANSLATE_TRANSLATE_H

namespace argparse {
class ArgumentParser;
}

namespace translate {

struct Options;

/*
  The exit codes of the translator, as in driver/returncodes.py.
*/
enum class ExitCode {
    SUCCESS = 0,
    // For invalid or unsupported input.
    SYSTEM_EXIT = 1,
    OUT_OF_MEMORY = 20,
    OUT_OF_TIME = 21,
    // If the budget is negative or a budget cost is not an integer.
    ERROR = 22,
    CRITICAL_ERROR = 30,
    INPUT_ERROR = 31
};

// Translates the PDDL task into a probabilistic SAS task.
ExitCode translate(const Options& options);

// Adds the subcommand 'translate', which runs the translator.
void add_translate_subcommand(argparse::ArgumentParser& arg_parser);

} // namespace translate

#endif
