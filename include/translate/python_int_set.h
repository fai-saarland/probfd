#ifndef TRANSLATE_PYTHON_INT_SET_H
#define TRANSLATE_PYTHON_INT_SET_H

#include <cstddef>
#include <vector>

namespace translate {

/*
  A set of non-negative ints that iterates in the order of a Python set
  with the same history, as the hash table of CPython 3.12 does. The
  Python translator iterates such sets of values, which decides the order
  of the operators it creates.
*/
class PythonIntSet {
    // The keys of the slots, or UNUSED or DUMMY.
    std::vector<int> table;
    std::size_t fill = 0;
    std::size_t used = 0;
    std::size_t finger = 0;

    static constexpr int UNUSED = -1;
    static constexpr int DUMMY = -2;

public:
    PythonIntSet();

    // As set(range(size)).
    static PythonIntSet range(int size);

    std::size_t size() const;

    bool contains(int key) const;

    void add(int key);

    // Removes the key, which the set must contain.
    void remove(int key);

    // Removes and returns an element. The set must not be empty.
    int pop();

    // As intersection_update.
    void intersection_update(const PythonIntSet& other);

    // The elements in the order of the Python set.
    std::vector<int> elements() const;

private:
    std::size_t mask() const;

    // The slot of the key, or nothing.
    std::ptrdiff_t find(int key) const;

    static void insert_clean(std::vector<int>& table, int key);

    void resize(std::size_t minused);
};

} // namespace translate

#endif
