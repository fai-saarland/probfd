#ifndef LANGUAGE_PLUGINS_VALUE_OPERATIONS_H
#define LANGUAGE_PLUGINS_VALUE_OPERATIONS_H

#include <cstddef>
#include <memory>
#include <new>
#include <type_traits>
#include <typeindex>
#include <typeinfo>
#include <utility>
#include <vector>

namespace language::plugins {

struct ListOperations;

/*
  The operations on the values of a C++ type T, which represents the values of
  a type of the language. They construct and destroy values in storage given by
  a pointer, so that values of any type can be stored in a byte buffer.
*/
struct ValueOperations {
    std::type_index type;
    std::size_t size;
    std::size_t alignment;

    // Move-constructs a value in the storage to from the value from.
    void (*move_construct)(void* to, void* from);

    // Copy-constructs a value in the storage to, or nullptr if T is not
    // copyable.
    void (*copy_construct)(void* to, const void* from);

    void (*destroy)(void* value);

    // The list operations if T is a std::vector, and nullptr otherwise.
    const ListOperations* list;

    /*
      Returns the operations of std::vector<T>, or is nullptr if lists of T are
      nested too deeply, see MAX_LIST_DEPTH.
    */
    const ValueOperations& (*list_type)();

    // Constructs the value with the given index if T is an enum, and is
    // nullptr otherwise.
    void (*construct_enum)(void* to, int index);
};

// The operations on a std::vector<E> for the operations of its elements.
struct ListOperations {
    const ValueOperations* element;

    // Constructs an empty list in the storage with the given capacity.
    void (*construct_empty)(void* list, std::size_t capacity);

    // Appends the element by moving it into the list.
    void (*append)(void* list, void* element);

    std::size_t (*size)(const void* list);

    // Move-constructs the element with the index in the storage to.
    void (*move_element)(void* list, std::size_t index, void* to);
};

/*
  The maximal number of nested std::vector of value operations: there are
  operations for std::vector<std::vector<T>>, but not for deeper nested lists.
*/
inline constexpr std::size_t MAX_LIST_DEPTH = 2;

template <typename T>
const ValueOperations& get_value_operations();

namespace detail {
template <typename T>
constexpr std::size_t list_depth = 0;

template <typename T>
constexpr std::size_t list_depth<std::vector<T>> = 1 + list_depth<T>;

// std::vector<T> claims to be copy-constructible even if T is not.
template <typename T>
constexpr bool is_copyable = std::is_copy_constructible_v<T>;

template <typename T>
constexpr bool is_copyable<std::vector<T>> = is_copyable<T>;

template <typename T>
struct ListOperationsOf {
    static constexpr const ListOperations* get()
    {
        return nullptr;
    }
};

template <typename E>
struct ListOperationsOf<std::vector<E>> {
    static const ListOperations* get()
    {
        static const ListOperations operations{
            .element = &get_value_operations<E>(),
            .construct_empty =
                [](void* list, std::size_t capacity) {
                    auto* vector = ::new (list) std::vector<E>();
                    vector->reserve(capacity);
                },
            .append =
                [](void* list, void* element) {
                    static_cast<std::vector<E>*>(list)->push_back(
                        std::move(*static_cast<E*>(element)));
                },
            .size =
                [](const void* list) {
                    return static_cast<const std::vector<E>*>(list)->size();
                },
            .move_element =
                [](void* list, std::size_t index, void* to) {
                    auto& vector = *static_cast<std::vector<E>*>(list);
                    ::new (to) E(std::move(vector[index]));
                }};
        return &operations;
    }
};

template <typename T>
ValueOperations make_value_operations()
{
    ValueOperations operations{
        .type = typeid(T),
        .size = sizeof(T),
        .alignment = alignof(T),
        .move_construct =
            [](void* to, void* from) {
                ::new (to) T(std::move(*static_cast<T*>(from)));
            },
        .copy_construct = nullptr,
        .destroy = [](void* value) { std::destroy_at(static_cast<T*>(value)); },
        .list = ListOperationsOf<T>::get(),
        .list_type = nullptr,
        .construct_enum = nullptr};

    if constexpr (is_copyable<T>) {
        operations.copy_construct = [](void* to, const void* from) {
            ::new (to) T(*static_cast<const T*>(from));
        };
    }

    if constexpr (list_depth<T> < MAX_LIST_DEPTH) {
        operations.list_type = &get_value_operations<std::vector<T>>;
    }

    if constexpr (std::is_enum_v<T>) {
        operations.construct_enum = [](void* to, int index) {
            ::new (to) T(static_cast<T>(index));
        };
    }

    return operations;
}
} // namespace detail

// Returns the operations on the values of T.
template <typename T>
const ValueOperations& get_value_operations()
{
    static const ValueOperations operations =
        detail::make_value_operations<T>();
    return operations;
}

} // namespace language::plugins

#endif
