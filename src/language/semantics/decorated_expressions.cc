#include "language/semantics/decorated_expressions.h"

#include "language/semantics/declaration.h"

#include "language/bytecode/emitter.h"

#include "language/context.h"

#include "language/bindings/feature.h"
#include "language/bindings/feature_documentation.h"
#include "language/plugins/function_value.h"
#include "language/semantics/types.h"

#include <algorithm>
#include <cassert>
#include <iostream>
#include <limits>
#include <ranges>

using namespace std;

namespace language::semantics {

std::vector<VariableDefinition> DecoratedExpression::prune_unused_definitions()
{
    std::vector<VariableDefinition> defs;
    prune_unused_definitions(defs);
    return defs;
}

std::unique_ptr<DecoratedExpression>
compress(std::unique_ptr<DecoratedExpression> expr)
{
    auto* p = expr->compress();
    if (p != expr.get()) {
        expr.reset(p);
    }

    return expr;
}

void DecoratedExpression::print_as_operand(std::ostream& out) const
{
    print(out, 0);
}

namespace {

// Prints the expression in parentheses.
void print_parenthesized(std::ostream& out, const DecoratedExpression& expr)
{
    std::print(out, "(");
    expr.print(out, 0);
    std::print(out, ")");
}

} // namespace

FunctionArgument::FunctionArgument(std::unique_ptr<DecoratedExpression> value)
    : value(std::move(value))
{
}

DecoratedExpression& FunctionArgument::get_value()
{
    return *value;
}

const DecoratedExpression& FunctionArgument::get_value() const
{
    return *value;
}

DecoratedLetExpression::DecoratedLetExpression(
    std::list<VariableDefinition> decorated_variable_definitions,
    std::unique_ptr<DecoratedExpression> nested_value)
    : decorated_variable_definitions(std::move(decorated_variable_definitions))
    , nested_value(std::move(nested_value))
{
}

void DecoratedLetExpression::prune_unused_definitions(
    std::vector<VariableDefinition>& defs)
{
    nested_value->prune_unused_definitions(defs);

    for (auto& declaration :
         std::views::reverse(decorated_variable_definitions)) {
        if (declaration.usages.empty()) {
            declaration.variable_expression->remove_variable_usages();
        }
    }

    auto r = std::ranges::stable_partition(
        decorated_variable_definitions,
        [](const auto& declaration) { return !declaration.usages.empty(); });

    defs.append_range(r | std::views::as_rvalue);

    decorated_variable_definitions.erase(r.begin(), r.end());
}

void DecoratedLetExpression::collect_variable_uses(VariableUses& uses) const
{
    for (const auto& declaration : decorated_variable_definitions) {
        declaration.variable_expression->collect_variable_uses(uses);
    }
    nested_value->collect_variable_uses(uses);
}

void DecoratedLetExpression::remove_variable_usages()
{
    for (const auto& declaration : decorated_variable_definitions) {
        declaration.variable_expression->remove_variable_usages();
    }
}

DecoratedExpression* DecoratedLetExpression::compress()
{
    auto* p = nested_value->compress();
    if (p != nested_value.get()) {
        nested_value.reset(p);
    }

    if (decorated_variable_definitions.empty()) {
        return nested_value.release();
    }

    return this;
}

void DecoratedLetExpression::emit(bytecode::Emitter& emitter) const
{
    TraceBlock _(emitter, "Constructing let-expression");

    // A variable may be used by the definitions after it.
    VariableUses uses;
    collect_variable_uses(uses);

    for (const auto& declaration : decorated_variable_definitions) {
        TraceBlock _(
            emitter,
            "Constructing variable '{}'",
            declaration.identifier);
        declaration.variable_expression->emit(emitter);
        emitter.define_local(declaration, uses[&declaration]);
    }

    {
        TraceBlock _(emitter, "Constructing nested value");
        nested_value->emit(emitter);
    }

    for (const auto& declaration :
         std::views::reverse(decorated_variable_definitions)) {
        emitter.emit_end_local(declaration);
    }
}

void DecoratedLetExpression::print(std::ostream& out, std::size_t indent) const
{
    std::println(out, "{:{}}let", "", indent);

    if (!decorated_variable_definitions.empty()) {
        {
            const auto& declaration = decorated_variable_definitions.front();
            std::print(out, "{:{}}", "", indent + 4);
            std::print(out, "{} := ", declaration.identifier);
            declaration.variable_expression->print(out, 0);
        }

        for (const auto& declaration :
             decorated_variable_definitions | std::views::drop(1)) {
            std::println(out, ",");
            std::print(out, "{:{}}", "", indent + 4);
            std::print(out, "{} := ", declaration.identifier);
            declaration.variable_expression->print(out, 0);
        }
    }

    std::println(out);
    std::println(out, "{:{}}in", "", indent);

    nested_value->print(out, indent + 4);
}

void DecoratedLetExpression::print_as_operand(std::ostream& out) const
{
    print_parenthesized(out, *this);
}

DecoratedFunctionCallExpression::DecoratedFunctionCallExpression(
    const shared_ptr<const bindings::Feature>& feature,
    vector<std::pair<std::string, FunctionArgument>>&& arguments)
    : feature(feature)
    , arguments(std::move(arguments))
{
}

void DecoratedFunctionCallExpression::collect_variable_uses(
    VariableUses& uses) const
{
    for (const auto& arg : arguments | views::values) {
        arg.get_value().collect_variable_uses(uses);
    }
}

void DecoratedFunctionCallExpression::remove_variable_usages()
{
    for (auto& arg : arguments | views::values) {
        arg.get_value().remove_variable_usages();
    }
}

DecoratedExpression* DecoratedFunctionCallExpression::compress()
{
    for (auto& arg : arguments | views::values) {
        auto* p = arg.value->compress();
        if (p != arg.value.get()) {
            arg.value.reset(p);
        }
    }

    return this;
}

void DecoratedFunctionCallExpression::emit(bytecode::Emitter& emitter) const
{
    TraceBlock _(
        emitter,
        "Constructing feature '{}'",
        feature->get_qualified_name());

    const std::vector<bindings::ArgumentInfo>& argument_infos =
        feature->get_arguments();
    std::vector<std::size_t> argument_positions;
    argument_positions.reserve(arguments.size());
    for (const auto& [key, arg] : arguments) {
        TraceBlock _(emitter, "Constructing argument '{}'", key);
        const auto it = std::ranges::find(
            argument_infos,
            key,
            &bindings::ArgumentInfo::key);
        assert(it != argument_infos.end());
        argument_positions.push_back(it - argument_infos.begin());
        arg.get_value().emit(emitter);
    }

    emitter.emit_call(feature, std::move(argument_positions));
}

void DecoratedFunctionCallExpression::print(
    std::ostream& out,
    std::size_t indent) const
{
    std::print(
        out,
        "{:>{}}(",
        feature->get_qualified_name(),
        indent + feature->get_qualified_name().size());

    // The default values of the arguments that are not given are printed
    // like the given arguments.
    if (!arguments.empty()) {
        {
            const auto& [key, arg] = arguments.front();
            std::print(out, "{}=", key);
            arg.get_value().print(out, 0);
        }

        for (const auto& [key, arg] : arguments | std::views::drop(1)) {
            std::print(out, ", {}=", key);
            arg.get_value().print(out, 0);
        }
    }

    std::print(out, ")");
}

DecoratedIndirectFunctionCallExpression::
    DecoratedIndirectFunctionCallExpression(
        std::unique_ptr<DecoratedExpression> callee,
        vector<std::unique_ptr<DecoratedExpression>>&& arguments,
        const Type& result_type)
    : callee(std::move(callee))
    , arguments(std::move(arguments))
    , result_type(result_type)
{
}

void DecoratedIndirectFunctionCallExpression::collect_variable_uses(
    VariableUses& uses) const
{
    callee->collect_variable_uses(uses);
    for (const auto& argument : arguments) {
        argument->collect_variable_uses(uses);
    }
}

void DecoratedIndirectFunctionCallExpression::remove_variable_usages()
{
    callee->remove_variable_usages();
    for (const auto& argument : arguments) {
        argument->remove_variable_usages();
    }
}

DecoratedExpression* DecoratedIndirectFunctionCallExpression::compress()
{
    if (auto* p = callee->compress(); p != callee.get()) {
        callee.reset(p);
    }

    for (auto& argument : arguments) {
        if (auto* p = argument->compress(); p != argument.get()) {
            argument.reset(p);
        }
    }

    return this;
}

void DecoratedIndirectFunctionCallExpression::emit(
    bytecode::Emitter& emitter) const
{
    TraceBlock _(emitter, "Calling function value");

    {
        TraceBlock _(emitter, "Constructing callee");
        callee->emit(emitter);
    }

    for (std::size_t i = 0; i != arguments.size(); ++i) {
        TraceBlock _(emitter, "Constructing argument {}", i + 1);
        arguments[i]->emit(emitter);
    }

    emitter.emit_call_indirect(arguments.size(), result_type);
}

void DecoratedIndirectFunctionCallExpression::print(
    std::ostream& out,
    std::size_t indent) const
{
    callee->print(out, indent);
    std::print(out, "(");

    if (!arguments.empty()) {
        arguments.front()->print(out, 0);

        for (const auto& argument : arguments | std::views::drop(1)) {
            std::print(out, ", ");
            argument->print(out, 0);
        }
    }

    std::print(out, ")");
}

DecoratedFeatureExpression::DecoratedFeatureExpression(
    std::shared_ptr<const bindings::Feature> feature)
    : feature(std::move(feature))
{
}

void DecoratedFeatureExpression::emit(bytecode::Emitter& emitter) const
{
    TraceBlock _(
        emitter,
        "Constructing function value '{}'",
        feature->get_qualified_name());
    emitter.emit_constant(
        plugins::FunctionValue{feature->get_vm_function(),
                               feature->get_qualified_name()});
}

void DecoratedFeatureExpression::print(std::ostream& out, std::size_t indent)
    const
{
    std::print(
        out,
        "{:>{}}",
        feature->get_qualified_name(),
        indent + feature->get_qualified_name().size());
}

DecoratedConditionalExpression::DecoratedConditionalExpression(
    std::unique_ptr<DecoratedExpression> condition,
    std::unique_ptr<DecoratedExpression> then_branch,
    std::unique_ptr<DecoratedExpression> else_branch,
    const Type& type)
    : condition(std::move(condition))
    , then_branch(std::move(then_branch))
    , else_branch(std::move(else_branch))
    , type(type)
{
}

void DecoratedConditionalExpression::collect_variable_uses(
    VariableUses& uses) const
{
    condition->collect_variable_uses(uses);
    then_branch->collect_variable_uses(uses);
    else_branch->collect_variable_uses(uses);
}

void DecoratedConditionalExpression::remove_variable_usages()
{
    condition->remove_variable_usages();
    then_branch->remove_variable_usages();
    else_branch->remove_variable_usages();
}

DecoratedExpression* DecoratedConditionalExpression::compress()
{
    for (auto* expression : {&condition, &then_branch, &else_branch}) {
        if (auto* p = (*expression)->compress(); p != expression->get()) {
            expression->reset(p);
        }
    }

    return this;
}

void DecoratedConditionalExpression::emit(bytecode::Emitter& emitter) const
{
    TraceBlock _(emitter, "Constructing conditional");

    {
        TraceBlock _(emitter, "Constructing condition");
        condition->emit(emitter);
    }

    VariableUses then_uses;
    then_branch->collect_variable_uses(then_uses);
    VariableUses else_uses;
    else_branch->collect_variable_uses(else_uses);

    emitter.emit_conditional(
        type,
        then_uses,
        else_uses,
        [&] {
            TraceBlock _(emitter, "Constructing then-branch");
            then_branch->emit(emitter);
        },
        [&] {
            TraceBlock _(emitter, "Constructing else-branch");
            else_branch->emit(emitter);
        });
}

void DecoratedConditionalExpression::print(
    std::ostream& out,
    std::size_t indent) const
{
    std::print(out, "{:{}}if ", "", indent);
    condition->print(out, 0);
    std::print(out, " then ");
    then_branch->print(out, 0);
    std::print(out, " else ");
    else_branch->print(out, 0);
}

void DecoratedConditionalExpression::print_as_operand(std::ostream& out) const
{
    print_parenthesized(out, *this);
}

DecoratedListExpression::DecoratedListExpression(
    vector<std::unique_ptr<DecoratedExpression>>&& elements,
    const Type& type)
    : elements(std::move(elements))
    , type(type)
{
}

void DecoratedListExpression::collect_variable_uses(VariableUses& uses) const
{
    for (const auto& element : elements) {
        element->collect_variable_uses(uses);
    }
}

void DecoratedListExpression::remove_variable_usages()
{
    for (const auto& el : elements) {
        el->remove_variable_usages();
    }
}

DecoratedExpression* DecoratedListExpression::compress()
{
    for (auto& el : elements) {
        auto* p = el->compress();
        if (p != el.get()) {
            el.reset(p);
        }
    }

    return this;
}

void DecoratedListExpression::emit(bytecode::Emitter& emitter) const
{
    TraceBlock _(emitter, "Constructing list");
    int i = 0;
    for (const std::unique_ptr<DecoratedExpression>& element : elements) {
        TraceBlock _(emitter, "Constructing element {}", i);
        element->emit(emitter);
        ++i;
    }
    emitter.emit_make_list(elements.size(), type);
}

void DecoratedListExpression::print(std::ostream& out, std::size_t indent) const
{
    std::print(out, "{:>{}}", "[", indent + 1);

    if (!elements.empty()) {
        {
            const auto& el = elements.front();
            el->print(out, 0);
        }

        for (const auto& el : elements | std::views::drop(1)) {
            std::print(out, ", ");
            el->print(out, 0);
        }
    }

    std::print(out, "]");
}

DecoratedUnaryExpression::DecoratedUnaryExpression(
    Token token,
    std::unique_ptr<DecoratedExpression> operand)
    : token(std::move(token))
    , operand(std::move(operand))
{
}

void DecoratedUnaryExpression::collect_variable_uses(VariableUses& uses) const
{
    operand->collect_variable_uses(uses);
}

void DecoratedUnaryExpression::remove_variable_usages()
{
    operand->remove_variable_usages();
}

DecoratedExpression* DecoratedUnaryExpression::compress()
{
    auto* p = operand->compress();
    if (p != operand.get()) {
        operand.reset(p);
    }
    return this;
}

void DecoratedUnaryExpression::emit(bytecode::Emitter& emitter) const
{
    operand->emit(emitter);

    switch (token.type) {
    case TokenType::PLUS:
        // The operand is an int or a double, which the unary plus leaves
        // unchanged.
        break;
    case TokenType::MINUS: emitter.emit_negate(); break;
    default: emitter.error("Unknown unary expression operand: {}", token);
    }
}

void DecoratedUnaryExpression::print(std::ostream& out, std::size_t indent)
    const
{
    std::print(out, "{:{}}{}", "", indent, token.content);
    operand->print_as_operand(out);
}

void DecoratedUnaryExpression::print_as_operand(std::ostream& out) const
{
    print_parenthesized(out, *this);
}

DecoratedBinaryExpression::DecoratedBinaryExpression(
    Token token,
    std::unique_ptr<DecoratedExpression> left,
    std::unique_ptr<DecoratedExpression> right)
    : token(std::move(token))
    , left(std::move(left))
    , right(std::move(right))
{
}

void DecoratedBinaryExpression::collect_variable_uses(VariableUses& uses) const
{
    left->collect_variable_uses(uses);
    right->collect_variable_uses(uses);
}

void DecoratedBinaryExpression::remove_variable_usages()
{
    left->remove_variable_usages();
    right->remove_variable_usages();
}

DecoratedExpression* DecoratedBinaryExpression::compress()
{
    for (std::unique_ptr<DecoratedExpression>* operand : {&left, &right}) {
        auto* p = (*operand)->compress();
        if (p != operand->get()) {
            operand->reset(p);
        }
    }
    return this;
}

void DecoratedBinaryExpression::emit(bytecode::Emitter& emitter) const
{
    TraceBlock _(emitter, "Applying operator '{}'", token.content);

    left->emit(emitter);
    right->emit(emitter);

    bytecode::ArithmeticOperator op = bytecode::ArithmeticOperator::ADD;
    switch (token.type) {
    case TokenType::PLUS: op = bytecode::ArithmeticOperator::ADD; break;
    case TokenType::MINUS: op = bytecode::ArithmeticOperator::SUBTRACT; break;
    case TokenType::STAR: op = bytecode::ArithmeticOperator::MULTIPLY; break;
    case TokenType::SLASH: op = bytecode::ArithmeticOperator::DIVIDE; break;
    case TokenType::PERCENT:
        op = bytecode::ArithmeticOperator::REMAINDER;
        break;
    default: emitter.error("Unknown binary operator: {}", token);
    }

    emitter.emit_arithmetic(op);
}

void DecoratedBinaryExpression::print(std::ostream& out, std::size_t indent)
    const
{
    std::print(out, "{:{}}", "", indent);
    left->print_as_operand(out);
    std::print(out, " {} ", token.content);
    right->print_as_operand(out);
}

void DecoratedBinaryExpression::print_as_operand(std::ostream& out) const
{
    print_parenthesized(out, *this);
}

DecoratedLocalIdentifierExpression::DecoratedLocalIdentifierExpression(
    VariableDefinition& declaration)
    : declaration(&declaration)
{
}

void DecoratedLocalIdentifierExpression::collect_variable_uses(
    VariableUses& uses) const
{
    ++uses[declaration];
}

void DecoratedLocalIdentifierExpression::remove_variable_usages()
{
    const auto it = std::ranges::find(declaration->usages, this);
    assert(it != declaration->usages.end());
    declaration->usages.erase(it);
}

DecoratedExpression* DecoratedLocalIdentifierExpression::compress()
{
    return this;
}

void DecoratedLocalIdentifierExpression::emit(bytecode::Emitter& emitter) const
{
    TraceBlock _(emitter, "Looking up variable '{}'", declaration->identifier);
    emitter.emit_load_local(*declaration);
}

void DecoratedLocalIdentifierExpression::print(
    std::ostream& out,
    std::size_t indent) const
{
    std::print(
        out,
        "{:>{}}",
        declaration->identifier,
        indent + declaration->identifier.size());
}

DecoratedBoolLiteralExpression::DecoratedBoolLiteralExpression(bool value)
    : value(value)
{
}

void DecoratedBoolLiteralExpression::emit(bytecode::Emitter& emitter) const
{
    TraceBlock _(emitter, "Constructing bool value from '{}'", value);
    emitter.emit_constant(value);
}

void DecoratedBoolLiteralExpression::print(
    std::ostream& out,
    std::size_t indent) const
{
    std::print(out, "{}", std::string(indent, ' '));
    std::print(out, "{}", value);
}

DecoratedStringLiteralExpression::DecoratedStringLiteralExpression(string value)
    : value(std::move(value))
{
}

void DecoratedStringLiteralExpression::emit(bytecode::Emitter& emitter) const
{
    TraceBlock _(emitter, "Constructing string value from '{}'", value);
    if (!(value.starts_with('"') && value.ends_with('"'))) {
        emitter.error(
            "String literal value is not enclosed in quotation marks"
            " (this should have been caught before constructing this "
            "Expression).");
    }
    /*
      We are not doing any further syntax checking. Escaped symbols other than
      \n will just ignore the escaping \ (e.g., \t is treated as t, not as a
      tab). Strings ending in \ will not produce an error but should be excluded
      by the previous steps.
    */
    string result;
    result.reserve(value.length() - 2);
    bool escaped = false;
    for (const char c : value.substr(1, value.size() - 2)) {
        if (escaped) {
            escaped = false;
            if (c == 'n') {
                result += '\n';
            } else {
                result += c;
            }
        } else if (c == '\\') {
            escaped = true;
        } else {
            result += c;
        }
    }
    emitter.emit_constant(std::move(result));
}

void DecoratedStringLiteralExpression::print(
    std::ostream& out,
    std::size_t indent) const
{
    std::print(out, "{:>{}}", value, indent + value.size());
}

DecoratedIntLiteralExpression::DecoratedIntLiteralExpression(string value)
    : value(std::move(value))
{
}

void DecoratedIntLiteralExpression::emit(bytecode::Emitter& emitter) const
{
    TraceBlock _(emitter, "Constructing int value from '{}'", value);
    if (value.empty()) {
        emitter.error(
            "Empty value in int constant '{}'"
            " (this should have been caught before constructing this "
            "Expression).",
            value);
    }

    if (value == "infinity") {
        emitter.emit_constant(numeric_limits<int>::max());
        return;
    }

    // The separators of the digits have no meaning.
    string digits = value;
    std::erase(digits, '\'');

    istringstream stream(digits);
    int x;
    stream >> noskipws >> x;
    if (stream.fail() || !stream.eof()) {
        emitter.error(
            "Could not parse int constant '{}'"
            " (this should have been caught before constructing this "
            "Expression).",
            value);
    }

    // Reserve highest value for "infinity".
    if (x == numeric_limits<int>::max()) {
        emitter.error(
            "Absolute value of integer constant too large: '{}'",
            value);
    }
    emitter.emit_constant(x);
}

void DecoratedIntLiteralExpression::print(std::ostream& out, std::size_t indent)
    const
{
    std::print(out, "{}", std::string(indent, ' '));
    std::print(out, "{}", value);
}

DecoratedFloatLiteralExpression::DecoratedFloatLiteralExpression(string value)
    : value(std::move(value))
{
}

void DecoratedFloatLiteralExpression::emit(bytecode::Emitter& emitter) const
{
    TraceBlock _(emitter, "Constructing float value from '{}'", value);
    if (value == "infinity") {
        emitter.emit_constant(numeric_limits<double>::infinity());
        return;
    }

    // The separators of the digits have no meaning.
    string digits = value;
    std::erase(digits, '\'');

    istringstream stream(digits);
    double x;
    stream >> noskipws >> x;
    if (stream.fail() || !stream.eof()) {
        emitter.error(
            "Could not parse double constant '{}"
            " (this should have been caught before constructing this "
            "Expression).",
            value);
    }
    emitter.emit_constant(x);
}

void DecoratedFloatLiteralExpression::print(
    std::ostream& out,
    std::size_t indent) const
{
    std::print(out, "{}", std::string(indent, ' '));
    std::print(out, "{}", value);
}

DecoratedEnumValueExpression::DecoratedEnumValueExpression(
    const EnumType& type,
    int index)
    : type(type)
    , index(index)
{
}

void DecoratedEnumValueExpression::emit(bytecode::Emitter& emitter) const
{
    emitter.emit_constant(
        bytecode::Constant(*type.get_value_operations(), index));
}

void DecoratedEnumValueExpression::print(std::ostream& out, std::size_t indent)
    const
{
    std::print(
        out,
        "{}{}::{}",
        std::string(indent, ' '),
        type.name(),
        type.get_documented_enum_values()[index].first);
}

namespace {

// Prints the conversion of the value as convert<From, To>(value).
void print_conversion(
    std::ostream& out,
    std::size_t indent,
    const Type& from_type,
    const Type& to_type,
    const DecoratedExpression& value)
{
    std::print(
        out,
        "{:{}}convert<{}, {}>(",
        "",
        indent,
        from_type.name(),
        to_type.name());
    value.print(out, 0);
    std::print(out, ")");
}

} // namespace

DecoratedConversionCallExpression::DecoratedConversionCallExpression(
    std::unique_ptr<DecoratedExpression> value,
    const Type& from_type,
    const Type& to_type,
    ConversionFunction function)
    : value(std::move(value))
    , from_type(from_type)
    , to_type(to_type)
    , function(function)
{
}

void DecoratedConversionCallExpression::collect_variable_uses(
    VariableUses& uses) const
{
    value->collect_variable_uses(uses);
}

void DecoratedConversionCallExpression::remove_variable_usages()
{
    value->remove_variable_usages();
}

DecoratedExpression* DecoratedConversionCallExpression::compress()
{
    if (auto* p = value->compress(); p != value.get()) {
        value.reset(p);
    }
    return this;
}

void DecoratedConversionCallExpression::emit(bytecode::Emitter& emitter) const
{
    TraceBlock _(emitter, "Constructing value that requires conversion");
    {
        TraceBlock _(
            emitter,
            "Constructing value of type '{}'",
            from_type.name());
        value->emit(emitter);
    }
    {
        TraceBlock _(
            emitter,
            "Converting constructed value from '{}' to '{}'",
            from_type.name(),
            to_type.name());
        emitter.emit_call_conversion(function, to_type);
    }
}

void DecoratedConversionCallExpression::print(
    std::ostream& out,
    std::size_t indent) const
{
    print_conversion(out, indent, from_type, to_type, *value);
}

DecoratedListConversionExpression::DecoratedListConversionExpression(
    std::unique_ptr<DecoratedExpression> value,
    Conversion conversion)
    : value(std::move(value))
    , conversion(std::move(conversion))
{
}

void DecoratedListConversionExpression::collect_variable_uses(
    VariableUses& uses) const
{
    value->collect_variable_uses(uses);
}

void DecoratedListConversionExpression::remove_variable_usages()
{
    value->remove_variable_usages();
}

DecoratedExpression* DecoratedListConversionExpression::compress()
{
    if (auto* p = value->compress(); p != value.get()) {
        value.reset(p);
    }
    return this;
}

void DecoratedListConversionExpression::emit(bytecode::Emitter& emitter) const
{
    const Type& from_type = conversion.get_from_type();
    const Type& to_type = conversion.get_to_type();

    TraceBlock _(emitter, "Constructing list that requires conversion");
    {
        TraceBlock _(
            emitter,
            "Constructing value of type '{}'",
            from_type.name());
        value->emit(emitter);
    }
    {
        TraceBlock _(
            emitter,
            "Converting constructed value from '{}' to '{}'",
            from_type.name(),
            to_type.name());
        emitter.emit_convert(conversion);
    }
}

void DecoratedListConversionExpression::print(
    std::ostream& out,
    std::size_t indent) const
{
    print_conversion(
        out,
        indent,
        conversion.get_from_type(),
        conversion.get_to_type(),
        *value);
}

std::unique_ptr<DecoratedExpression> make_conversion_expression(
    std::unique_ptr<DecoratedExpression> value,
    const Conversion& conversion)
{
    if (const ConversionFunction function = conversion.get_function()) {
        return std::make_unique<DecoratedConversionCallExpression>(
            std::move(value),
            conversion.get_from_type(),
            conversion.get_to_type(),
            function);
    }

    return std::make_unique<DecoratedListConversionExpression>(
        std::move(value),
        conversion);
}

DecoratedLiteralSuffixExpression::DecoratedLiteralSuffixExpression(
    std::shared_ptr<const bindings::Feature> suffix,
    std::unique_ptr<DecoratedExpression> literal)
    : suffix(std::move(suffix))
    , literal(std::move(literal))
{
}

void DecoratedLiteralSuffixExpression::emit(bytecode::Emitter& emitter) const
{
    TraceBlock _(
        emitter,
        "Applying literal suffix '{}'",
        suffix->get_qualified_name());
    literal->emit(emitter);
    emitter.emit_call(suffix, {0});
}

void DecoratedLiteralSuffixExpression::print(
    std::ostream& out,
    std::size_t indent) const
{
    literal->print(out, indent);
    std::print(out, "{}", suffix->get_key());
}

DecoratedLambdaExpression::DecoratedLambdaExpression(
    const LambdaType& type,
    std::list<VariableDefinition> parameters,
    std::unique_ptr<DecoratedExpression> body)
    : type(type)
    , parameters(std::move(parameters))
    , body(std::move(body))
{
}

const LambdaType& DecoratedLambdaExpression::get_type() const
{
    return type;
}

const std::list<VariableDefinition>&
DecoratedLambdaExpression::get_parameters() const
{
    return parameters;
}

const DecoratedExpression& DecoratedLambdaExpression::get_body() const
{
    return *body;
}

void DecoratedLambdaExpression::emit(bytecode::Emitter& emitter) const
{
    TraceBlock _(emitter, "Constructing lambda");

    VariableUses uses;
    body->collect_variable_uses(uses);

    std::vector<const VariableDefinition*> parameter_definitions;
    for (const VariableDefinition& parameter : parameters) {
        parameter_definitions.push_back(&parameter);
    }

    emitter.emit_lambda(*this, parameter_definitions, uses, [&] {
        body->emit(emitter);
    });
}

void DecoratedLambdaExpression::print(std::ostream& out, std::size_t indent)
    const
{
    std::print(out, "{:{}}fun(", "", indent);
    bool first = true;
    for (const VariableDefinition& parameter : parameters) {
        if (!first) std::print(out, ", ");
        first = false;
        std::print(
            out,
            "{} : {}",
            parameter.identifier,
            parameter.type->name());
    }
    std::print(out, ") -> {}: ", type.get_result_type().name());
    body->print(out, 0);
}

void DecoratedLambdaExpression::print_as_operand(std::ostream& out) const
{
    print_parenthesized(out, *this);
}

void DecoratedLambdaExpression::remove_variable_usages()
{
    body->remove_variable_usages();
}

DecoratedExpression* DecoratedLambdaExpression::compress()
{
    if (auto* p = body->compress(); p != body.get()) {
        body.reset(p);
    }

    return this;
}

DecoratedLambdaCallExpression::DecoratedLambdaCallExpression(
    std::unique_ptr<DecoratedExpression> callee,
    const DecoratedLambdaExpression& lambda,
    vector<std::unique_ptr<DecoratedExpression>> arguments)
    : callee(std::move(callee))
    , lambda(lambda)
    , arguments(std::move(arguments))
{
}

void DecoratedLambdaCallExpression::emit(bytecode::Emitter& emitter) const
{
    TraceBlock _(emitter, "Calling lambda");

    {
        TraceBlock _(emitter, "Constructing callee");
        callee->emit(emitter);
    }

    for (std::size_t i = 0; i != arguments.size(); ++i) {
        TraceBlock _(emitter, "Constructing argument {}", i + 1);
        arguments[i]->emit(emitter);
    }

    emitter.emit_call_lambda(lambda, arguments.size());
}

void DecoratedLambdaCallExpression::collect_variable_uses(
    VariableUses& uses) const
{
    callee->collect_variable_uses(uses);
    for (const auto& argument : arguments) {
        argument->collect_variable_uses(uses);
    }
}

void DecoratedLambdaCallExpression::print(std::ostream& out, std::size_t indent)
    const
{
    callee->print(out, indent);
    std::print(out, "(");

    if (!arguments.empty()) {
        arguments.front()->print(out, 0);

        for (const auto& argument : arguments | std::views::drop(1)) {
            std::print(out, ", ");
            argument->print(out, 0);
        }
    }

    std::print(out, ")");
}

void DecoratedLambdaCallExpression::remove_variable_usages()
{
    callee->remove_variable_usages();
    for (const auto& argument : arguments) {
        argument->remove_variable_usages();
    }
}

DecoratedExpression* DecoratedLambdaCallExpression::compress()
{
    if (auto* p = callee->compress(); p != callee.get()) {
        callee.reset(p);
    }

    for (auto& argument : arguments) {
        if (auto* p = argument->compress(); p != argument.get()) {
            argument.reset(p);
        }
    }

    return this;
}

} // namespace language::semantics
