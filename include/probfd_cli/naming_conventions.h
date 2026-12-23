#ifndef PROBFD_CLI_NAMING_CONVENTIONS_H
#define PROBFD_CLI_NAMING_CONVENTIONS_H

#include "language/qualified_names.h"

#include <string>
#include <vector>

namespace probfd::cli {

template <bool Bisimulation, bool Fret>
std::string add_wrapper_algo_suffix(const std::string& str)
{
    if constexpr (!Bisimulation) {
        if constexpr (!Fret) {
            return str;
        } else {
            return str + "_fret";
        }
    } else {
        if constexpr (!Fret) {
            return str + "_bisim";
        } else {
            return str + "_bisim_fret";
        }
    }
}

template <bool Bisimulation, bool Fret>
std::string add_mdp_type_to_option(const std::string& str)
{
    if constexpr (!Bisimulation) {
        if constexpr (!Fret) {
            return str;
        } else {
            return "q_" + str;
        }
    } else {
        if constexpr (!Fret) {
            return "b_" + str;
        } else {
            return "qb_" + str;
        }
    }
}

/*
  Adds the MDP type to the last component of a qualified name, given by its
  components, and returns the qualified name.
*/
template <bool Bisimulation, bool Fret>
std::string add_mdp_type_to_qualified_option(std::vector<std::string> path)
{
    path.back() = add_mdp_type_to_option<Bisimulation, Fret>(path.back());
    return language::format_qualified_name(path);
}

template <bool Bisimulation, bool Fret>
std::string add_mdp_type_to_category(const std::string& str)
{
    if constexpr (!Bisimulation) {
        if constexpr (!Fret) {
            return str;
        } else {
            return "Q" + str;
        }
    } else {
        if constexpr (!Fret) {
            return "B" + str;
        } else {
            return "QB" + str;
        }
    }
}

} // namespace probfd::cli

#endif