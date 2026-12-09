#pragma once

#include <iterator>
#include <limits>
#include <bit>
#include <cstdint>
#include <cassert>

namespace hk {

class numeric_iterator {
public:
    using iterator_category = std::input_iterator_tag;
    using value_type = uint32_t;
    using difference_type = std::ptrdiff_t;

    constexpr numeric_iterator() = default;
    constexpr numeric_iterator(const numeric_iterator&) = default;
    constexpr numeric_iterator& operator=(const numeric_iterator&) = default;

    constexpr numeric_iterator(value_type size, value_type count = 0) :
        _value((static_cast<uint64_t>(size) << 32) | count) {}
        
    constexpr numeric_iterator(size_t size, size_t count = 0) :
        numeric_iterator(static_cast<value_type>(size), static_cast<value_type>(count))
    {
        assert(size <= static_cast<size_t>(std::numeric_limits<value_type>::max()));
        assert(count <= static_cast<size_t>(std::numeric_limits<value_type>::max()));
    }

    [[nodiscard]] constexpr value_type size() const {
        return static_cast<value_type>(_value >> 32);
    }

    [[nodiscard]] constexpr value_type count() const {
        return static_cast<value_type>(_value);
    }

    [[nodiscard]] constexpr value_type operator*() const {
        return count();
    }

    [[nodiscard]] constexpr bool operator==(const std::default_sentinel_t&) const {
        return std::rotr(_value, 32) == _value;
    }

    [[nodiscard]] constexpr bool operator==(const numeric_iterator& other) const = default;

    constexpr numeric_iterator& operator++()
    {
        assert(*this != std::default_sentinel_t{});

        ++_value;
        return *this;
    }

    constexpr numeric_iterator operator++(int)
    {
        numeric_iterator tmp = *this;
        ++(*this);
        return tmp;
    }

    constexpr difference_type operator-(const numeric_iterator& other) const {
        assert(size() == other.size()); // Ensure both iterators are from the same range before subtracting counts.

        // Sizes are subtracted to zero, if the result of subtracting the counts
        // is negative, the result is sign-extended correctly when cast to
        // difference_type.
        return static_cast<difference_type>(_value - other._value);
    }

private:
    uint64_t _value = 0;
};




}
