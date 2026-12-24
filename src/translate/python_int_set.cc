#include "translate/python_int_set.h"

#include <cassert>
#include <utility>

namespace translate {

namespace {

constexpr std::size_t MIN_SIZE = 8;
constexpr std::size_t LINEAR_PROBES = 9;
constexpr int PERTURB_SHIFT = 5;

} // namespace

PythonIntSet::PythonIntSet()
    : table(MIN_SIZE, UNUSED)
{
}

PythonIntSet PythonIntSet::range(int size)
{
    PythonIntSet result;
    for (int key = 0; key != size; ++key) {
        result.add(key);
    }
    return result;
}

std::size_t PythonIntSet::size() const
{
    return used;
}

std::size_t PythonIntSet::mask() const
{
    return table.size() - 1;
}

std::ptrdiff_t PythonIntSet::find(int key) const
{
    // As set_lookkey: linear probes, then perturbed jumps.
    const std::size_t table_mask = mask();
    auto perturb = static_cast<std::size_t>(key);
    std::size_t i = static_cast<std::size_t>(key) & table_mask;
    for (;;) {
        const std::size_t probes =
            i + LINEAR_PROBES <= table_mask ? LINEAR_PROBES : 0;
        for (std::size_t j = i; j <= i + probes; ++j) {
            if (table[j] == UNUSED) {
                return -1;
            }
            if (table[j] == key) {
                return static_cast<std::ptrdiff_t>(j);
            }
        }
        perturb >>= PERTURB_SHIFT;
        i = (i * 5 + 1 + perturb) & table_mask;
    }
}

bool PythonIntSet::contains(int key) const
{
    return find(key) != -1;
}

void PythonIntSet::insert_clean(std::vector<int>& table, int key)
{
    const std::size_t table_mask = table.size() - 1;
    auto perturb = static_cast<std::size_t>(key);
    std::size_t i = static_cast<std::size_t>(key) & table_mask;
    for (;;) {
        const std::size_t probes =
            i + LINEAR_PROBES <= table_mask ? LINEAR_PROBES : 0;
        for (std::size_t j = i; j <= i + probes; ++j) {
            if (table[j] == UNUSED) {
                table[j] = key;
                return;
            }
        }
        perturb >>= PERTURB_SHIFT;
        i = (i * 5 + 1 + perturb) & table_mask;
    }
}

void PythonIntSet::resize(std::size_t minused)
{
    std::size_t new_size = MIN_SIZE;
    while (new_size <= minused) {
        new_size <<= 1;
    }
    std::vector<int> old_table =
        std::exchange(table, std::vector<int>(new_size, UNUSED));
    fill = used;
    for (const int key : old_table) {
        if (key >= 0) {
            insert_clean(table, key);
        }
    }
}

void PythonIntSet::add(int key)
{
    assert(key >= 0);
    // As set_add_entry: a new key takes the last dummy slot on its probe
    // sequence, if there is one, and otherwise the first unused slot.
    const std::size_t table_mask = mask();
    auto perturb = static_cast<std::size_t>(key);
    std::size_t i = static_cast<std::size_t>(key) & table_mask;
    std::ptrdiff_t freeslot = -1;
    for (;;) {
        const std::size_t probes =
            i + LINEAR_PROBES <= table_mask ? LINEAR_PROBES : 0;
        for (std::size_t j = i; j <= i + probes; ++j) {
            if (table[j] == UNUSED) {
                if (freeslot != -1) {
                    table[static_cast<std::size_t>(freeslot)] = key;
                    ++used;
                    return;
                }
                table[j] = key;
                ++fill;
                ++used;
                if (fill * 5 >= table_mask * 3) {
                    resize(used > 50000 ? used * 2 : used * 4);
                }
                return;
            }
            if (table[j] == DUMMY) {
                freeslot = static_cast<std::ptrdiff_t>(j);
            } else if (table[j] == key) {
                return;
            }
        }
        perturb >>= PERTURB_SHIFT;
        i = (i * 5 + 1 + perturb) & table_mask;
    }
}

void PythonIntSet::remove(int key)
{
    const std::ptrdiff_t slot = find(key);
    assert(slot != -1);
    table[static_cast<std::size_t>(slot)] = DUMMY;
    --used;
}

int PythonIntSet::pop()
{
    assert(used != 0);
    std::size_t j = finger & mask();
    while (table[j] < 0) {
        if (++j > mask()) {
            j = 0;
        }
    }
    const int key = table[j];
    table[j] = DUMMY;
    --used;
    finger = j + 1;
    return key;
}

void PythonIntSet::intersection_update(const PythonIntSet& other)
{
    // As set_intersection: iterate the smaller set and add the elements
    // that the larger one has to a new set.
    const PythonIntSet* larger = this;
    const PythonIntSet* smaller = &other;
    if (other.size() > size()) {
        std::swap(larger, smaller);
    }
    PythonIntSet result;
    for (const int key : smaller->elements()) {
        if (larger->contains(key)) {
            result.add(key);
        }
    }
    table = std::move(result.table);
    fill = result.fill;
    used = result.used;
}

std::vector<int> PythonIntSet::elements() const
{
    std::vector<int> result;
    for (const int key : table) {
        if (key >= 0) {
            result.push_back(key);
        }
    }
    return result;
}

} // namespace translate
