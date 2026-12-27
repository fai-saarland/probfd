#include "language/semantics/conversion.h"

#include "language/plugins/value_operations.h"
#include "language/semantics/types.h"

#include <cstddef>
#include <new>
#include <utility>

using namespace std;

using namespace language::plugins;

namespace language::semantics {

namespace {
/*
  Aligned storage for one value. The value in it is destroyed together with the
  storage once it is marked as constructed.
*/
class TemporaryValue {
    const ValueOperations& operations;
    void* data;
    bool constructed = false;

public:
    explicit TemporaryValue(const ValueOperations& operations)
        : operations(operations)
        , data(
              ::operator new(
                  operations.size,
                  align_val_t(operations.alignment)))
    {
    }

    ~TemporaryValue()
    {
        if (constructed) {
            operations.destroy(data);
        }
        ::operator delete(data, align_val_t(operations.alignment));
    }

    TemporaryValue(const TemporaryValue&) = delete;
    TemporaryValue& operator=(const TemporaryValue&) = delete;

    void* get() const
    {
        return data;
    }

    void mark_constructed()
    {
        constructed = true;
    }
};
} // namespace

Conversion::Conversion(
    const Type& from_type,
    const Type& to_type,
    ConversionFunction function,
    std::shared_ptr<const Conversion> element_conversion)
    : from_type(&from_type)
    , to_type(&to_type)
    , function(function)
    , element_conversion(std::move(element_conversion))
{
}

optional<Conversion>
Conversion::resolve(const Type& from_type, const Type& to_type)
{
    if (from_type == to_type) {
        return nullopt;
    }

    if (const ConversionFunction function =
            TypeRegistry::instance()->find_conversion(from_type, to_type)) {
        return Conversion(from_type, to_type, function, nullptr);
    }

    if (!from_type.is_list_type() || !to_type.is_list_type() ||
        to_type.is_empty_list_type()) {
        return nullopt;
    }

    if (from_type.is_empty_list_type()) {
        return Conversion(from_type, to_type, nullptr, nullptr);
    }

    const auto& from_list_type = static_cast<const ListType&>(from_type);
    const auto& to_list_type = static_cast<const ListType&>(to_type);
    optional<Conversion> element_conversion = resolve(
        from_list_type.get_nested_type(),
        to_list_type.get_nested_type());
    if (!element_conversion) {
        return nullopt;
    }

    return Conversion(
        from_type,
        to_type,
        nullptr,
        make_shared<const Conversion>(std::move(*element_conversion)));
}

const Type& Conversion::get_from_type() const
{
    return *from_type;
}

const Type& Conversion::get_to_type() const
{
    return *to_type;
}

ConversionFunction Conversion::get_function() const
{
    return function;
}

void Conversion::apply(void* from, void* to) const
{
    if (function) {
        function(from, to);
        return;
    }

    const ValueOperations& to_operations = *to_type->get_value_operations();
    const ListOperations& to_list = *to_operations.list;

    if (!element_conversion) {
        // The empty list converts into the empty list of the target type.
        to_list.construct_empty(to, 0);
        return;
    }

    const ListOperations& from_list = *from_type->get_value_operations()->list;
    const size_t size = from_list.size(from);
    to_list.construct_empty(to, size);

    try {
        for (size_t i = 0; i != size; ++i) {
            TemporaryValue element(*from_list.element);
            from_list.move_element(from, i, element.get());
            element.mark_constructed();

            TemporaryValue converted(*to_list.element);
            element_conversion->apply(element.get(), converted.get());
            converted.mark_constructed();

            to_list.append(to, converted.get());
        }
    } catch (...) {
        to_operations.destroy(to);
        throw;
    }
}

} // namespace language::semantics
