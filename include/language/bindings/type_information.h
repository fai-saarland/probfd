#ifndef LANGUAGE_BINDINGS_TYPE_INFORMATION_H
#define LANGUAGE_BINDINGS_TYPE_INFORMATION_H

#include "language/plugins/value_operations.h"

#include <memory>
#include <string>
#include <typeindex>
#include <typeinfo>

namespace language::bindings {
/*
  The TypeInformation class documents the type of the components created by
  features, e.g. "SearchAlgorithm" or "MergeStrategyFactory". Features can
  create components of any type: the information is only used for the
  documentation and in messages.
*/
class TypeInformation {
    std::type_index type;
    const plugins::ValueOperations& operations;
    std::string class_name;

    /*
      The category name should be "user-friendly". It is for example used
      as the name of the wiki page that documents this feature type.
      It follows wiki conventions (e.g. "Heuristic", "SearchAlgorithm",
      "ShrinkStrategy").
    */
    std::string category_name;

    /*
      General documentation for the feature type. This is included at
      the top of the wiki page for this feature type.
    */
    std::string synopsis;

protected:
    TypeInformation(
        std::type_index type,
        const plugins::ValueOperations& operations,
        const std::string& class_name,
        const std::string& category_name);

public:
    virtual ~TypeInformation() = default;

    void document_synopsis(const std::string& synopsis);

    std::type_index get_pointer_type() const;
    const plugins::ValueOperations& get_value_operations() const;
    std::string get_category_name() const;
    std::string get_class_name() const;
    std::string get_synopsis() const;
};

template <typename T>
class TypedTypeInformation : public TypeInformation {
public:
    explicit TypedTypeInformation(const std::string& category_name)
        : TypeInformation(
              typeid(std::shared_ptr<T>),
              plugins::get_value_operations<std::shared_ptr<T>>(),
              typeid(std::shared_ptr<T>).name(),
              category_name)
    {
    }
};

// Describes the feature type whose values are the values of T, not pointers to
// them as for TypedTypeInformation.
template <typename T>
class TypedValueTypeInformation : public TypeInformation {
public:
    explicit TypedValueTypeInformation(const std::string& category_name)
        : TypeInformation(
              typeid(T),
              plugins::get_value_operations<T>(),
              typeid(T).name(),
              category_name)
    {
    }
};
} // namespace language::bindings

#endif
