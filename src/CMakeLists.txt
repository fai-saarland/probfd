# See https://www.fast-downward.org/ForDevelopers/CMake
# for general information on adding source files and CMake libraries.
#
# All libraries are enabled by default and users can disable them by specifying
#    -DLIBRARY_FOO_ENABLED=FALSE
# The default behavior can be changed so all non-essential libraries are
# disabled by default by specifying
#    -DDISABLE_LIBRARIES_BY_DEFAULT=TRUE
# In that case, individual libraries can be enabled with
#    -DLIBRARY_FOO_ENABLED=TRUE
#
# Defining a new library:
#    create_library(
#        NAME <NAME>
#        [ HELP <HELP> ]
#        SOURCES
#            <FILE_1> [ <FILE_2> ... ]
#        [ DEPENDS <LIBRARY_NAME_1> [ <LIBRARY_NAME_2> ... ] ]
#        [ TARGET <TARGET_NAME> ]
#    )
#
# <HELP> is used to describe the cmake option, for example in ccmake.
# SOURCES lists the source files that are part of the library. Entries are
#    listed without extension. For an entry <file>, both <file>.h and <file>.cc
#    are added if the files exist.
# DEPENDS lists libraries that will be compiled as dependencies if this library
#    is enabled.
# TARGET links the library into the given target (e.g. probfd) if it is
#    enabled. Only libraries with a TARGET get a LIBRARY_<NAME>_ENABLED option;
#    all others are only compiled when needed as a dependency.

include(common_cxx_flags)
include(macros)
include(options)
include(FetchContent)

set_up_build_types("Debug;Release")
set_up_options()

FetchContent_Declare(
    argparse
    GIT_REPOSITORY https://github.com/t-kloessner/argparse.git
    GIT_TAG 1d16edc68e902fcd70fba4c12a1d48c7bcc7a8e2
    SYSTEM
)

FetchContent_MakeAvailable(argparse)

add_executable(probfd planner.cc search.cc list_features.cc translate.cc register_definitions.cc)
target_link_libraries(probfd PUBLIC argparse)

# On Windows we have to copy all DLLs next to the generated binary.
if (WIN32)
    copy_runtime_dlls_post_build(probfd)
endif ()

# Collect source files needed for the active plugins.
include(DownwardFiles)
include(ProbFDFiles)

include(LanguageFiles)
include(DownwardPlugins)
include(ProbFDPlugins)

# The translator is always part of the planner, as the subcommand 'translate'.
include(TranslateFiles)
target_link_libraries(probfd PUBLIC translate)

# Add tests as a subproject.
add_subdirectory(tests)