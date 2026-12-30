create_library(
    NAME context
    HELP "context class"
    HEADERS
        language/context
    SOURCES
        language/context
)


create_library(
    NAME plugins
    HELP "Plugin definition"
    HEADERS
        language/bindings/argument
        language/bindings/argument_caster
        language/bindings/argument_reader
        language/bindings/conversion_information
        language/bindings/enum_information
        language/bindings/feature
        language/bindings/feature_documentation
        language/bindings/plugin
        language/bindings/type_information
        language/plugins/function_value
        language/plugins/literal_suffixes
        language/plugins/registry
        language/plugins/registry_types
        language/plugins/value_operations
        language/semantics/conversion
        language/semantics/type_registry
        language/semantics/types
    SOURCES
        language/bindings/conversion_information
        language/bindings/enum_information
        language/bindings/feature
        language/bindings/feature_documentation
        language/bindings/plugin
        language/bindings/type_information
        language/plugins/literal_suffixes
        language/plugins/registry
        language/semantics/conversion
        language/semantics/type_registry
        language/semantics/types
    DEPENDS
        context
)

create_library(
    NAME parser
    HELP "Option parsing"
    HEADERS
        language/ast/ast_pretty_printer
        language/ast/expression
        language/ast/expression_visitor
        language/ast/expressions
        language/bytecode/emitter
        language/bytecode/program
        language/bytecode/virtual_machine
        language/keywords
        language/parser/lexical_analyzer
        language/parser/precedence
        language/parser/syntax_analyzer
        language/qualified_names
        language/semantics/declaration
        language/semantics/decorated_expression
        language/semantics/decorated_expressions
        language/semantics/expression_decorator
        language/token
        language/token_stream
    SOURCES
        language/ast/ast_pretty_printer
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