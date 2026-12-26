#ifndef TRANSLATE_H
#define TRANSLATE_H

namespace argparse {
class ArgumentParser;
}

namespace translate {

struct Options;

/*
  Translates the PDDL task into a probabilistic SAS task. Throws
  common::InputError for invalid or unsupported input and
  common::IncompatibleOptionsError for options that do not fit the task.
*/
void translate(const Options& options);

// Adds the subcommand 'translate', which runs the translator.
void add_translate_subcommand(argparse::ArgumentParser& arg_parser);

} // namespace translate

#endif
