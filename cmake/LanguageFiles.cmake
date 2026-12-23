create_library(
    NAME context
    HELP "context class"
    SOURCES
    language/context
)


create_library(
    NAME plugins
    HELP "Plugin definition"
    SOURCES
    language/plugins/doc_printer
    language/plugins/literal_suffixes
    language/plugins/plugin
    language/plugins/plugin_info
    language/plugins/raw_registry
    language/plugins/registry
    language/plugins/registry_types
    language/plugins/types
    language/plugins/type_registry
    DEPENDS
    context
)

create_library(
    NAME parser
    HELP "Option parsing"
    SOURCES
    language/ast/declaration
    language/ast/decorated_expressions
    language/ast/expression_decorator
    language/ast/expression_dumper
    language/ast/expression_visitor
    language/ast/expressions
    language/bytecode/emitter
    language/bytecode/program
    language/bytecode/virtual_machine
    language/parser/lexical_analyzer
    language/parser/syntax_analyzer
    language/token
    language/token_stream
    DEPENDS
    context
)