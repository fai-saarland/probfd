#ifndef LANGUAGE_PARSER_DECORATED_EXPRESSION_H
#define LANGUAGE_PARSER_DECORATED_EXPRESSION_H

#include <any>
#include <memory>
#include <string>
#include <vector>

namespace language::parser {
class ConstructContext;
struct VariableDefinition;
} // namespace language::parser

namespace language::parser {

class DecoratedExpression {
public:
    virtual ~DecoratedExpression() = default;

    std::vector<VariableDefinition> prune_unused_definitions();

    std::any construct() const;

    virtual void prune_unused_definitions(std::vector<VariableDefinition>&)
    {
    }

    virtual std::any construct(ConstructContext& context) const = 0;

    virtual void
    print(std::ostream& out, std::size_t indent, bool print_default_args)
        const = 0;

    virtual void remove_variable_usages()
    {
    }

    virtual DecoratedExpression* compress()
    {
        return this;
    }
};

std::unique_ptr<DecoratedExpression>
compress(std::unique_ptr<DecoratedExpression> expr);

} // namespace language::parser
#endif
