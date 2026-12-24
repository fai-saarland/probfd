#include "translate/pddl/pddl_types.h"

#include "translate/pddl/conditions.h"

#include <format>
#include <utility>

namespace translate::pddl {

std::string get_type_predicate_name(std::string_view type_name)
{
    return std::format("type@{}", type_name);
}

Type::Type(std::string name, std::optional<std::string> basetype_name)
    : name(std::move(name))
    , basetype_name(std::move(basetype_name))
{
}

std::string Type::to_string() const
{
    return name;
}

std::string Type::get_predicate_name() const
{
    return get_type_predicate_name(name);
}

TypedObject::TypedObject(std::string name, std::string type_name)
    : name(std::move(name))
    , type_name(std::move(type_name))
{
}

std::string TypedObject::to_string() const
{
    return std::format("{}: {}", name, type_name);
}

TypedObject
TypedObject::uniquify_name(TypeMap& type_map, Renamings& renamings) const
{
    if (!type_map.contains(name)) {
        type_map.emplace(name, type_name);
        return *this;
    }

    for (int counter = 1;; ++counter) {
        std::string new_name = std::format("{}{}", name, counter);
        if (!type_map.contains(new_name)) {
            renamings[name] = new_name;
            type_map.emplace(new_name, type_name);
            return TypedObject(std::move(new_name), type_name);
        }
    }
}

std::shared_ptr<const Atom> TypedObject::get_atom() const
{
    return std::make_shared<const Atom>(
        get_type_predicate_name(type_name),
        std::vector{name});
}

} // namespace translate::pddl
