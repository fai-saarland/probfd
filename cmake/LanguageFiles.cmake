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
    language/bindings/argument
    language/bindings/argument_caster
    language/bindings/argument_reader
    language/bindings/conversion_information
    language/bindings/enum_information
    language/bindings/feature
    language/bindings/feature_documentation
    language/bindings/plugin
    language/bindings/type_information
    language/plugins/doc_printer
    language/plugins/literal_suffixes
    language/plugins/raw_registry
    language/plugins/registry
    language/plugins/registry_types
    language/semantics/conversion
    language/semantics/type_registry
    language/semantics/types
    DEPENDS
    context
)

create_library(
    NAME parser
    HELP "Option parsing"
    SOURCES
    language/ast/ast_pretty_printer
    language/ast/expression_visitor
    language/ast/expressions
    language/bytecode/emitter
    language/bytecode/program
    language/bytecode/virtual_machine
    language/parser/lexical_analyzer
    language/parser/syntax_analyzer
    language/semantics/declaration
    language/semantics/decorated_expressions
    language/semantics/expression_decorator
    language/token
    language/token_stream
    DEPENDS
    context
)