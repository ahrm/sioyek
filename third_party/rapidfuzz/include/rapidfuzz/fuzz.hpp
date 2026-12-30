//  Licensed under the MIT License <http://opensource.org/licenses/MIT>.
//  SPDX-License-Identifier: MIT
//  RapidFuzz v4.2.0
//  Generated: 2026-12-30 12:35:13.446652
//  ----------------------------------------------------------
//  This file is an amalgamation of multiple different files.
//  You probably shouldn't edit it directly.
//  ----------------------------------------------------------
#ifndef RAPIDFUZZ_AMALGAMATED_HPP_INCLUDED
#define RAPIDFUZZ_AMALGAMATED_HPP_INCLUDED

#include <array>
#include <stdint.h>
#include <stdio.h>
#include <type_traits>
#include <vector>

#include <algorithm>
#include <array>
#include <stddef.h>
#include <stdint.h>
#include <utility>

namespace rapidfuzz {
namespace detail {

/* hashmap for integers which can only grow, but can't remove elements */
template <typename T_Key, typename T_Entry>
struct GrowingHashmap {
    using key_type = T_Key;
    using value_type = T_Entry;
    using size_type = unsigned int;

private:
    static constexpr size_type min_size = 8;
    struct MapElem {
        key_type key;
        value_type value = value_type();
    };

    int used;
    int fill;
    int mask;
    MapElem* m_map;

public:
    GrowingHashmap() : used(0), fill(0), mask(-1), m_map(nullptr)
    {}
    ~GrowingHashmap()
    {
        delete[] m_map;
    }

    GrowingHashmap(const GrowingHashmap& other)
        : used(other.used), fill(other.fill), mask(other.mask), m_map(nullptr)
    {
        if (other.m_map == nullptr) return;

        int size = mask + 1;
        m_map = new MapElem[static_cast<size_t>(size)];
        std::copy(other.m_map, other.m_map + size, m_map);
    }

    GrowingHashmap(GrowingHashmap&& other) noexcept : GrowingHashmap()
    {
        swap(*this, other);
    }

    GrowingHashmap& operator=(GrowingHashmap other)
    {
        swap(*this, other);
        return *this;
    }

    friend void swap(GrowingHashmap& first, GrowingHashmap& second) noexcept
    {
        std::swap(first.used, second.used);
        std::swap(first.fill, second.fill);
        std::swap(first.mask, second.mask);
        std::swap(first.m_map, second.m_map);
    }

    size_type size() const
    {
        return used;
    }
    size_type capacity() const
    {
        return mask + 1;
    }
    bool empty() const
    {
        return used == 0;
    }

    value_type get(key_type key) const noexcept
    {
        if (m_map == nullptr) return value_type();

        return m_map[lookup(key)].value;
    }

    value_type& operator[](key_type key) noexcept
    {
        if (m_map == nullptr) allocate();

        size_t i = lookup(key);

        if (m_map[i].value == value_type()) {
            /* resize when 2/3 full */
            if (++fill * 3 >= (mask + 1) * 2) {
                grow((used + 1) * 2);
                i = lookup(key);
            }

            used++;
        }

        m_map[i].key = key;
        return m_map[i].value;
    }

private:
    void allocate()
    {
        mask = min_size - 1;
        m_map = new MapElem[min_size];
    }

    /**
     * lookup key inside the hashmap using a similar collision resolution
     * strategy to CPython and Ruby
     */
    size_t lookup(key_type key) const
    {
        size_t hash = static_cast<size_t>(key);
        size_t i = hash & static_cast<size_t>(mask);

        if (m_map[i].value == value_type() || m_map[i].key == key) return i;

        size_t perturb = hash;
        while (true) {
            i = (i * 5 + perturb + 1) & static_cast<size_t>(mask);
            if (m_map[i].value == value_type() || m_map[i].key == key) return i;

            perturb >>= 5;
        }
    }

    void grow(int minUsed)
    {
        int newSize = mask + 1;
        while (newSize <= minUsed)
            newSize <<= 1;

        MapElem* oldMap = m_map;
        m_map = new MapElem[static_cast<size_t>(newSize)];

        fill = used;
        mask = newSize - 1;

        for (int i = 0; used > 0; i++)
            if (oldMap[i].value != value_type()) {
                size_t j = lookup(oldMap[i].key);

                m_map[j].key = oldMap[i].key;
                m_map[j].value = oldMap[i].value;
                used--;
            }

        used = fill;
        delete[] oldMap;
    }
};

template <typename T_Key, typename T_Entry>
struct HybridGrowingHashmap {
    using key_type = T_Key;
    using value_type = T_Entry;

    HybridGrowingHashmap()
    {
        m_extendedAscii.fill(value_type());
    }

    value_type get(char key) const noexcept
    {
        /** treat char as value between 0 and 127 for performance reasons */
        return m_extendedAscii[static_cast<uint8_t>(key)];
    }

    template <typename CharT>
    value_type get(CharT key) const noexcept
    {
        if (key >= 0 && key <= 255)
            return m_extendedAscii[static_cast<uint8_t>(key)];
        else
            return m_map.get(static_cast<key_type>(key));
    }

    value_type& operator[](char key) noexcept
    {
        /** treat char as value between 0 and 127 for performance reasons */
        return m_extendedAscii[static_cast<uint8_t>(key)];
    }

    template <typename CharT>
    value_type& operator[](CharT key)
    {
        if (key >= 0 && key <= 255)
            return m_extendedAscii[static_cast<uint8_t>(key)];
        else
            return m_map[static_cast<key_type>(key)];
    }

private:
    GrowingHashmap<key_type, value_type> m_map;
    std::array<value_type, 256> m_extendedAscii;
};

} // namespace detail
} // namespace rapidfuzz

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <stdio.h>
#include <vector>

namespace rapidfuzz {
namespace detail {

template <typename T, bool IsConst>
struct BitMatrixView {

    using value_type = T;
    using size_type = size_t;
    using pointer = typename std::conditional<IsConst, const value_type*, value_type*>::type;
    using reference = typename std::conditional<IsConst, const value_type&, value_type&>::type;

    BitMatrixView(pointer vector, size_type cols) noexcept : m_vector(vector), m_cols(cols)
    {}

    reference operator[](size_type col) noexcept
    {
        assert(col < m_cols);
        return m_vector[col];
    }

    size_type size() const noexcept
    {
        return m_cols;
    }

private:
    pointer m_vector;
    size_type m_cols;
};

template <typename T>
struct BitMatrix {

    using value_type = T;

    BitMatrix() : m_rows(0), m_cols(0), m_matrix(nullptr)
    {}

    BitMatrix(size_t rows, size_t cols, T val) : m_rows(rows), m_cols(cols), m_matrix(nullptr)
    {
        if (m_rows && m_cols) m_matrix = new T[m_rows * m_cols];
        std::fill_n(m_matrix, m_rows * m_cols, val);
    }

    BitMatrix(const BitMatrix& other) : m_rows(other.m_rows), m_cols(other.m_cols), m_matrix(nullptr)
    {
        if (m_rows && m_cols) m_matrix = new T[m_rows * m_cols];
        std::copy(other.m_matrix, other.m_matrix + m_rows * m_cols, m_matrix);
    }

    BitMatrix(BitMatrix&& other) noexcept : m_rows(0), m_cols(0), m_matrix(nullptr)
    {
        other.swap(*this);
    }

    BitMatrix& operator=(BitMatrix&& other) noexcept
    {
        other.swap(*this);
        return *this;
    }

    BitMatrix& operator=(const BitMatrix& other)
    {
        BitMatrix temp = other;
        temp.swap(*this);
        return *this;
    }

    void swap(BitMatrix& rhs) noexcept
    {
        using std::swap;
        swap(m_rows, rhs.m_rows);
        swap(m_cols, rhs.m_cols);
        swap(m_matrix, rhs.m_matrix);
    }

    ~BitMatrix()
    {
        delete[] m_matrix;
    }

    BitMatrixView<value_type, false> operator[](size_t row) noexcept
    {
        assert(row < m_rows);
        return {&m_matrix[row * m_cols], m_cols};
    }

    BitMatrixView<value_type, true> operator[](size_t row) const noexcept
    {
        assert(row < m_rows);
        return {&m_matrix[row * m_cols], m_cols};
    }

    size_t rows() const noexcept
    {
        return m_rows;
    }

    size_t cols() const noexcept
    {
        return m_cols;
    }

private:
    size_t m_rows;
    size_t m_cols;
    T* m_matrix;
};

template <typename T>
struct ShiftedBitMatrix {
    using value_type = T;

    ShiftedBitMatrix()
    {}

    ShiftedBitMatrix(size_t rows, size_t cols, T val) : m_matrix(rows, cols, val), m_offsets(rows)
    {}

    ShiftedBitMatrix(const ShiftedBitMatrix& other) : m_matrix(other.m_matrix), m_offsets(other.m_offsets)
    {}

    ShiftedBitMatrix(ShiftedBitMatrix&& other) noexcept
    {
        other.swap(*this);
    }

    ShiftedBitMatrix& operator=(ShiftedBitMatrix&& other) noexcept
    {
        other.swap(*this);
        return *this;
    }

    ShiftedBitMatrix& operator=(const ShiftedBitMatrix& other)
    {
        ShiftedBitMatrix temp = other;
        temp.swap(*this);
        return *this;
    }

    void swap(ShiftedBitMatrix& rhs) noexcept
    {
        using std::swap;
        swap(m_matrix, rhs.m_matrix);
        swap(m_offsets, rhs.m_offsets);
    }

    bool test_bit(size_t row, size_t col, bool default_ = false) const noexcept
    {
        ptrdiff_t offset = m_offsets[row];

        if (offset < 0) {
            col += static_cast<size_t>(-offset);
        }
        else if (col >= static_cast<size_t>(offset)) {
            col -= static_cast<size_t>(offset);
        }
        /* bit on the left of the band */
        else {
            return default_;
        }

        size_t word_size = sizeof(value_type) * 8;
        size_t col_word = col / word_size;
        value_type col_mask = value_type(1) << (col % word_size);

        return bool(m_matrix[row][col_word] & col_mask);
    }

    BitMatrixView<value_type, false> operator[](size_t row) noexcept
    {
        return m_matrix[row];
    }

    BitMatrixView<value_type, true> operator[](size_t row) const noexcept
    {
        return m_matrix[row];
    }

    void set_offset(size_t row, ptrdiff_t offset)
    {
        m_offsets[row] = offset;
    }

private:
    BitMatrix<value_type> m_matrix;
    std::vector<ptrdiff_t> m_offsets;
};

} // namespace detail
} // namespace rapidfuzz

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <iterator>
#include <limits>
#include <memory>
#include <ostream>
#include <stdexcept>
#include <stdint.h>
#include <sys/types.h>
#include <type_traits>
#include <utility>
#include <vector>
#if defined(__has_include)
#    if __has_include(<version>)
#        include <version>
#    endif
#endif

#if ((defined(_MSVC_LANG) && _MSVC_LANG >= 201703L) || __cplusplus >= 201703L)
#    define RAPIDFUZZ_DEDUCTION_GUIDES
#endif

/* older versions of msvc have bugs in their if constexpr support
 * see https://github.com/rapidfuzz/rapidfuzz-cpp/issues/122
 * since we don't know the exact version this was fixed in, use the earliest we could test
 */
#if defined(_MSC_VER) && _MSC_VER < 1920
#    define RAPIDFUZZ_IF_CONSTEXPR_AVAILABLE 0
#    define RAPIDFUZZ_IF_CONSTEXPR if
#elif ((defined(_MSVC_LANG) && _MSVC_LANG >= 201703L) || __cplusplus >= 201703L)
#    define RAPIDFUZZ_DEDUCTION_GUIDES
#    define RAPIDFUZZ_IF_CONSTEXPR_AVAILABLE 1
#    define RAPIDFUZZ_IF_CONSTEXPR if constexpr
#else
#    define RAPIDFUZZ_IF_CONSTEXPR_AVAILABLE 0
#    define RAPIDFUZZ_IF_CONSTEXPR if
#endif

#if defined(_MSC_VER) && !defined(__clang__) && _MSC_VER < 1910
#    define RAPIDFUZZ_CONSTEXPR_CXX14 inline
#elif ((defined(_MSVC_LANG) && _MSVC_LANG >= 201402L) || __cplusplus >= 201402L)
#    define RAPIDFUZZ_CONSTEXPR_CXX14 constexpr
#else
#    define RAPIDFUZZ_CONSTEXPR_CXX14 inline
#endif

/* MSVC does not inline unroll in hot loops: it calls a function for every character and keeps the
 * interleaved vectors in memory. RAPIDFUZZ_FORCE_INLINE forces the helpers inline and
 * RAPIDFUZZ_FORCE_INLINE_CALLS the calls to the lambdas passed to them (accepted in C++14 and C++17 since
 * MSVC 19.37). GCC and Clang are left alone, since forcing it there makes some loops slower.
 * Only for functions that are already inline; place it after inline or constexpr */
#if defined(_MSC_VER) && !defined(__clang__)
#    define RAPIDFUZZ_FORCE_INLINE __forceinline
#else
#    define RAPIDFUZZ_FORCE_INLINE
#endif

#if defined(_MSC_VER) && !defined(__clang__) && _MSC_VER >= 1937
#    define RAPIDFUZZ_FORCE_INLINE_CALLS [[msvc::forceinline_calls]]
#else
#    define RAPIDFUZZ_FORCE_INLINE_CALLS
#endif

/* Keeps rarely used code out of line, so the compiler does not add code for it in front of the common case.
 * Place it in front of the return type */
#if defined(_MSC_VER) && !defined(__clang__)
#    define RAPIDFUZZ_NOINLINE __declspec(noinline)
#elif defined(__GNUC__) || defined(__clang__)
#    define RAPIDFUZZ_NOINLINE __attribute__((noinline))
#else
#    define RAPIDFUZZ_NOINLINE
#endif

/* little endian is assumed, since the compilers that do not define __BYTE_ORDER__ (e.g. MSVC) only target
 * little endian */
#if defined(__BYTE_ORDER__) && defined(__ORDER_BIG_ENDIAN__) && __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
#    define RAPIDFUZZ_BIG_ENDIAN
#endif

#include <iterator>
#include <utility>

namespace rapidfuzz {

namespace detail {
template <typename T>
auto inner_type(T const*) -> T;

template <typename T>
auto inner_type(T const&) -> typename T::value_type;
} // namespace detail

template <typename T>
using char_type = decltype(detail::inner_type(std::declval<T const&>()));

/* backport of std::iter_value_t from C++20
 * This does not cover the complete functionality, but should be enough for
 * the use cases in this library
 */
template <typename T>
using iter_value_t = typename std::iterator_traits<T>::value_type;

// taken from
// https://stackoverflow.com/questions/16893992/check-if-type-can-be-explicitly-converted
template <typename From, typename To>
struct is_explicitly_convertible {
    template <typename T>
    static void f(T);

    template <typename F, typename T>
    static constexpr auto test(int /*unused*/) -> decltype(f(static_cast<T>(std::declval<F>())), true)
    {
        return true;
    }

    template <typename F, typename T>
    static constexpr auto test(...) -> bool
    {
        return false;
    }

    static bool const value = test<From, To>(0);
};

template <bool B, class T = void>
using rf_enable_if_t = typename std::enable_if<B, T>::type;

} // namespace rapidfuzz

namespace rapidfuzz {
namespace detail {

static inline void assume(bool b)
{
#if defined(__clang__)
    __builtin_assume(b);
#elif defined(__GNUC__) || defined(__GNUG__)
    if (!b) __builtin_unreachable();
#elif defined(_MSC_VER)
    __assume(b);
#endif
}

/* backport of std::void_t from C++17 */
template <typename...>
struct make_void {
    using type = void;
};

template <typename T>
using remove_cvref_t = typename std::remove_cv<typename std::remove_reference<T>::type>::type;

/*
 * Containers with contiguous storage (std::string, std::vector, std::array, std::string_view, ...) are
 * converted to pointers, since algorithms can compare multiple characters at once for pointers.
 *
 * This is detected through function overload SFINAE (instead of class template partial specialization),
 * since clang does not treat access errors (e.g. the protected, deleted std::vector<bool>::data) as
 * substitution failures in the latter.
 */
template <typename T>
auto has_contiguous_data_test(int) -> std::integral_constant<
    bool,
    std::is_pointer<decltype(std::declval<T&>().data())>::value &&
        std::is_same<remove_cvref_t<typename std::remove_pointer<decltype(std::declval<T&>().data())>::type>,
                     remove_cvref_t<typename T::value_type>>::value>;

template <typename T>
auto has_contiguous_data_test(long) -> std::false_type;

template <typename T>
struct has_contiguous_data : decltype(has_contiguous_data_test<T>(0)) {};

namespace to_begin_detail {
using std::begin;

template <typename CharT>
CharT* to_begin(CharT* s)
{
    return s;
}

template <typename T>
auto to_begin(T& x) -> rapidfuzz::rf_enable_if_t<has_contiguous_data<T>::value, decltype(x.data())>
{
    return x.data();
}

template <typename T>
auto to_begin(T& x) -> rapidfuzz::rf_enable_if_t<!has_contiguous_data<T>::value, decltype(begin(x))>
{
    return begin(x);
}
} // namespace to_begin_detail

using to_begin_detail::to_begin;

namespace to_end_detail {
using std::end;

template <typename CharT>
CharT* to_end(CharT* s)
{
    assume(s != nullptr);
    while (*s != 0)
        ++s;

    return s;
}

template <typename T>
auto to_end(T& x) -> rapidfuzz::rf_enable_if_t<has_contiguous_data<T>::value, decltype(x.data())>
{
    return x.data() + static_cast<ptrdiff_t>(x.size());
}

template <typename T>
auto to_end(T& x) -> rapidfuzz::rf_enable_if_t<!has_contiguous_data<T>::value, decltype(end(x))>
{
    return end(x);
}
} // namespace to_end_detail

using to_end_detail::to_end;

/*
 * Ranges are read-only, so `T*` and `const T*` behave identically. To make
 * sure the algorithms are only instantiated once for both (e.g. for the
 * cached scorers, which hold their string in a `const` member, and for the
 * uncached functions called with `T*`), a Range over a raw pointer always
 * uses `const T*` (enforced by a static_assert in Range). Use MutableRange
 * for output buffers.
 */
template <typename Iter>
struct canonical_iterator {
    using type = Iter;
};

template <typename T>
struct canonical_iterator<T*> {
    using type = const T*;
};

template <typename Iter>
using canonical_iterator_t = typename canonical_iterator<Iter>::type;

template <typename Iter>
class Range {
    static_assert(std::is_same<Iter, canonical_iterator_t<Iter>>::value,
                  "Range over a raw pointer has to use a pointer to const (use MutableRange for output "
                  "buffers). This avoids instantiating every algorithm twice for T* and const T*");

    Iter _first;
    Iter _last;
    size_t _size;

public:
    using value_type = typename std::iterator_traits<Iter>::value_type;
    using iterator = Iter;
    using reverse_iterator = std::reverse_iterator<iterator>;

    Range(Iter first, Iter last) : _first(first), _last(last)
    {
        assert(std::distance(_first, _last) >= 0);
        _size = static_cast<size_t>(std::distance(_first, _last));
    }

    Range(Iter first, Iter last, size_t size) : _first(first), _last(last), _size(size)
    {}

    template <typename T>
    Range(T& x) : Range(to_begin(x), to_end(x))
    {}

    iterator begin() const noexcept
    {
        return _first;
    }
    iterator end() const noexcept
    {
        return _last;
    }

    reverse_iterator rbegin() const noexcept
    {
        return reverse_iterator(end());
    }
    reverse_iterator rend() const noexcept
    {
        return reverse_iterator(begin());
    }

    size_t size() const
    {
        return _size;
    }

    bool empty() const
    {
        return size() == 0;
    }
    explicit operator bool() const
    {
        return !empty();
    }

    template <typename... Dummy, typename IterCopy = Iter,
              typename = rapidfuzz::rf_enable_if_t<
                  std::is_base_of<std::random_access_iterator_tag,
                                  typename std::iterator_traits<IterCopy>::iterator_category>::value>>
    auto operator[](size_t n) const -> decltype(*_first)
    {
        return _first[static_cast<ptrdiff_t>(n)];
    }

    void remove_prefix(size_t n)
    {
        std::advance(_first, static_cast<ptrdiff_t>(n));
        _size -= n;
    }

    void remove_suffix(size_t n)
    {
        std::advance(_last, -static_cast<ptrdiff_t>(n));
        _size -= n;
    }

    Range subseq(size_t pos = 0, size_t count = std::numeric_limits<size_t>::max())
    {
        if (pos > size()) throw std::out_of_range("Index out of range in Range::substr");

        Range res = *this;
        res.remove_prefix(pos);
        if (count < res.size()) res.remove_suffix(res.size() - count);

        return res;
    }

    const value_type& front() const
    {
        return *_first;
    }

    const value_type& back() const
    {
        return *(_last - 1);
    }

    Range<reverse_iterator> reversed() const
    {
        return {rbegin(), rend(), _size};
    }

    friend std::ostream& operator<<(std::ostream& os, const Range& seq)
    {
        os << "[";
        for (auto x : seq)
            os << static_cast<uint64_t>(x) << ", ";
        os << "]";
        return os;
    }
};

#ifdef RAPIDFUZZ_DEDUCTION_GUIDES
template <typename T>
Range(T*, T*) -> Range<const T*>;

template <typename T>
Range(T&) -> Range<canonical_iterator_t<decltype(to_begin(std::declval<T&>()))>>;
#endif

template <typename T>
class MutableRange {
    T* _first;
    size_t _size;

public:
    MutableRange(T* first, size_t size) : _first(first), _size(size)
    {}

    T* begin() const noexcept
    {
        return _first;
    }
    T* end() const noexcept
    {
        return _first + _size;
    }
    size_t size() const noexcept
    {
        return _size;
    }
    T& operator[](size_t n) const
    {
        return _first[n];
    }
};

template <typename Iter>
auto make_range(Iter first, Iter last) -> Range<canonical_iterator_t<Iter>>
{
    return Range<canonical_iterator_t<Iter>>(first, last);
}

#if defined(__cpp_lib_concepts) && defined(__cpp_concepts)
/* iterators into contiguous storage (e.g. of std::vector or std::string) are converted to pointers */
template <std::contiguous_iterator Iter>
    requires(!std::is_pointer_v<Iter>)
auto make_range(Iter first, Iter last)
{
    auto first_ptr = std::to_address(first);
    using Ptr = canonical_iterator_t<decltype(first_ptr)>;
    return Range<Ptr>(first_ptr, first_ptr + (last - first));
}
#endif

template <typename T>
auto make_range(T& x) -> Range<canonical_iterator_t<decltype(to_begin(x))>>
{
    return {to_begin(x), to_end(x)};
}

template <typename InputIt1, typename InputIt2>
inline bool operator==(const Range<InputIt1>& a, const Range<InputIt2>& b)
{
    if (a.size() != b.size()) return false;

    return std::equal(a.begin(), a.end(), b.begin());
}

template <typename InputIt1, typename InputIt2>
inline bool operator!=(const Range<InputIt1>& a, const Range<InputIt2>& b)
{
    return !(a == b);
}

template <typename InputIt1, typename InputIt2>
inline bool operator<(const Range<InputIt1>& a, const Range<InputIt2>& b)
{
    return (std::lexicographical_compare(a.begin(), a.end(), b.begin(), b.end()));
}

template <typename InputIt1, typename InputIt2>
inline bool operator>(const Range<InputIt1>& a, const Range<InputIt2>& b)
{
    return b < a;
}

template <typename InputIt1, typename InputIt2>
inline bool operator<=(const Range<InputIt1>& a, const Range<InputIt2>& b)
{
    return !(b < a);
}

template <typename InputIt1, typename InputIt2>
inline bool operator>=(const Range<InputIt1>& a, const Range<InputIt2>& b)
{
    return !(a < b);
}

template <typename InputIt>
using RangeVec = std::vector<Range<InputIt>>;

} // namespace detail
} // namespace rapidfuzz

#include <bitset>
#include <cassert>
#include <cstddef>
#include <limits>
#include <stdint.h>
#include <type_traits>

#if defined(_MSC_VER) && !defined(__clang__)
#    include <intrin.h>
#endif

#if defined(__has_builtin)
#    if __has_builtin(__builtin_addcll)
#        define RAPIDFUZZ_HAS_BUILTIN_ADDCLL 1
#    endif
#endif

#if !defined(RAPIDFUZZ_HAS_BUILTIN_ADDCLL) && (defined(__x86_64__) || defined(_M_X64))
#    if !defined(_MSC_VER) || defined(__clang__)
#        include <immintrin.h>
#    endif
#    define RAPIDFUZZ_HAS_ADDCARRY_U64 1
#endif

namespace rapidfuzz {
namespace detail {

template <typename T>
T bit_mask_lsb(size_t n)
{
    T mask = static_cast<T>(-1);
    if (n < sizeof(T) * 8) {
        mask += static_cast<T>(static_cast<T>(1) << n);
    }
    return mask;
}

template <typename T>
bool bittest(T a, int bit)
{
    return (a >> bit) & 1;
}

/*
 * shift right without undefined behavior for shifts > bit width
 */
template <typename U>
constexpr uint64_t shr64(uint64_t a, U shift)
{
    return (shift < 64) ? a >> shift : 0;
}

/*
 * shift left without undefined behavior for shifts > bit width
 */
template <typename U>
constexpr uint64_t shl64(uint64_t a, U shift)
{
    return (shift < 64) ? a << shift : 0;
}

inline uint64_t addc64(uint64_t a, uint64_t b, uint64_t carryin, uint64_t* carryout)
{
#if defined(RAPIDFUZZ_HAS_BUILTIN_ADDCLL)
    unsigned long long carry;
    unsigned long long res = __builtin_addcll(a, b, carryin, &carry);
    *carryout = carry;
    return res;
#elif defined(RAPIDFUZZ_HAS_ADDCARRY_U64)
    unsigned long long res;
    *carryout = _addcarry_u64(static_cast<unsigned char>(carryin), a, b, &res);
    return res;
#else
    // this isn't detected as add carry chain by many compilers
    a += carryin;
    *carryout = a < carryin;
    a += b;
    *carryout |= a < b;
    return a;
#endif
}

template <typename T, typename U>
RAPIDFUZZ_CONSTEXPR_CXX14 T ceil_div(T a, U divisor)
{
    T _div = static_cast<T>(divisor);
    return a / _div + static_cast<T>(a % _div != 0);
}

static inline size_t popcount(uint64_t x)
{
    return std::bitset<64>(x).count();
}

static inline size_t popcount(uint32_t x)
{
    return std::bitset<32>(x).count();
}

static inline size_t popcount(uint16_t x)
{
    return std::bitset<16>(x).count();
}

static inline size_t popcount(uint8_t x)
{
    static constexpr uint8_t bit_count[256] = {
        0, 1, 1, 2, 1, 2, 2, 3, 1, 2, 2, 3, 2, 3, 3, 4, 1, 2, 2, 3, 2, 3, 3, 4, 2, 3, 3, 4, 3, 4, 4, 5,
        1, 2, 2, 3, 2, 3, 3, 4, 2, 3, 3, 4, 3, 4, 4, 5, 2, 3, 3, 4, 3, 4, 4, 5, 3, 4, 4, 5, 4, 5, 5, 6,
        1, 2, 2, 3, 2, 3, 3, 4, 2, 3, 3, 4, 3, 4, 4, 5, 2, 3, 3, 4, 3, 4, 4, 5, 3, 4, 4, 5, 4, 5, 5, 6,
        2, 3, 3, 4, 3, 4, 4, 5, 3, 4, 4, 5, 4, 5, 5, 6, 3, 4, 4, 5, 4, 5, 5, 6, 4, 5, 5, 6, 5, 6, 6, 7,
        1, 2, 2, 3, 2, 3, 3, 4, 2, 3, 3, 4, 3, 4, 4, 5, 2, 3, 3, 4, 3, 4, 4, 5, 3, 4, 4, 5, 4, 5, 5, 6,
        2, 3, 3, 4, 3, 4, 4, 5, 3, 4, 4, 5, 4, 5, 5, 6, 3, 4, 4, 5, 4, 5, 5, 6, 4, 5, 5, 6, 5, 6, 6, 7,
        2, 3, 3, 4, 3, 4, 4, 5, 3, 4, 4, 5, 4, 5, 5, 6, 3, 4, 4, 5, 4, 5, 5, 6, 4, 5, 5, 6, 5, 6, 6, 7,
        3, 4, 4, 5, 4, 5, 5, 6, 4, 5, 5, 6, 5, 6, 6, 7, 4, 5, 5, 6, 5, 6, 6, 7, 5, 6, 6, 7, 6, 7, 7, 8};
    return bit_count[x];
}

template <typename T>
RAPIDFUZZ_CONSTEXPR_CXX14 T rotl(T x, unsigned int n)
{
    unsigned int num_bits = std::numeric_limits<T>::digits;
    assert(n < num_bits);
    unsigned int count_mask = num_bits - 1;

#if _MSC_VER && !defined(__clang__)
#    pragma warning(push)
/* unary minus operator applied to unsigned type, result still unsigned */
#    pragma warning(disable : 4146)
#endif
    return (x << n) | (x >> (-n & count_mask));
#if _MSC_VER && !defined(__clang__)
#    pragma warning(pop)
#endif
}

/**
 * Extract the lowest set bit from a. If no bits are set in a returns 0.
 */
template <typename T>
constexpr T blsi(T a)
{
#if _MSC_VER && !defined(__clang__)
#    pragma warning(push)
/* unary minus operator applied to unsigned type, result still unsigned */
#    pragma warning(disable : 4146)
#endif
    return a & -a;
#if _MSC_VER && !defined(__clang__)
#    pragma warning(pop)
#endif
}

/**
 * Clear the lowest set bit in a.
 */
template <typename T>
constexpr T blsr(T x)
{
    return x & (x - 1);
}

/**
 * Sets all the lower bits of the result to 1 up to and including lowest set bit (=1) in a.
 * If a is zero, blsmsk sets all bits to 1.
 */
template <typename T>
constexpr T blsmsk(T a)
{
    return a ^ (a - 1);
}

#if defined(_MSC_VER) && !defined(__clang__)
static inline unsigned int countr_zero(uint32_t x)
{
    unsigned long trailing_zero = 0;
    _BitScanForward(&trailing_zero, x);
    return trailing_zero;
}

#    if defined(_M_ARM) || defined(_M_X64)
static inline unsigned int countr_zero(uint64_t x)
{
    unsigned long trailing_zero = 0;
    _BitScanForward64(&trailing_zero, x);
    return trailing_zero;
}
#    else
static inline unsigned int countr_zero(uint64_t x)
{
    uint32_t msh = (uint32_t)(x >> 32);
    uint32_t lsh = (uint32_t)(x & 0xFFFFFFFF);
    if (lsh != 0) return countr_zero(lsh);
    return 32 + countr_zero(msh);
}
#    endif

#else /*  gcc / clang */
static inline unsigned int countr_zero(uint32_t x)
{
    return static_cast<unsigned int>(__builtin_ctz(x));
}

static inline unsigned int countr_zero(uint64_t x)
{
    return static_cast<unsigned int>(__builtin_ctzll(x));
}
#endif

static inline unsigned int countr_zero(uint16_t x)
{
    return countr_zero(static_cast<uint32_t>(x));
}

static inline unsigned int countr_zero(uint8_t x)
{
    return countr_zero(static_cast<uint32_t>(x));
}

#if defined(_MSC_VER) && !defined(__clang__)
static inline unsigned int countl_zero(uint32_t x)
{
    unsigned long index = 0;
    _BitScanReverse(&index, x);
    return 31 - index;
}

#    if defined(_M_ARM) || defined(_M_X64)
static inline unsigned int countl_zero(uint64_t x)
{
    unsigned long index = 0;
    _BitScanReverse64(&index, x);
    return 63 - index;
}
#    else
static inline unsigned int countl_zero(uint64_t x)
{
    uint32_t msh = (uint32_t)(x >> 32);
    uint32_t lsh = (uint32_t)(x & 0xFFFFFFFF);
    if (msh != 0) return countl_zero(msh);
    return 32 + countl_zero(lsh);
}
#    endif
#else /*  gcc / clang */
static inline unsigned int countl_zero(uint32_t x)
{
    return static_cast<unsigned int>(__builtin_clz(x));
}

static inline unsigned int countl_zero(uint64_t x)
{
    return static_cast<unsigned int>(__builtin_clzll(x));
}
#endif

template <typename T, T N, T Pos = 0, bool IsEmpty = (N == 0)>
struct UnrollImpl;

template <typename T, T N, T Pos>
struct UnrollImpl<T, N, Pos, false> {
    template <typename F>
    static RAPIDFUZZ_FORCE_INLINE void call(F&& f)
    {
        RAPIDFUZZ_FORCE_INLINE_CALLS f(Pos);
        UnrollImpl<T, N - 1, Pos + 1>::call(std::forward<F>(f));
    }
};

template <typename T, T N, T Pos>
struct UnrollImpl<T, N, Pos, true> {
    template <typename F>
    static void call(F&&)
    {}
};

template <typename T, T N, class F>
RAPIDFUZZ_CONSTEXPR_CXX14 RAPIDFUZZ_FORCE_INLINE void unroll(F&& f)
{
    UnrollImpl<T, N>::call(f);
}

} // namespace detail
} // namespace rapidfuzz

namespace rapidfuzz {
namespace detail {

struct BitvectorHashmap {
    BitvectorHashmap() : m_map()
    {}

    template <typename CharT>
    uint64_t get(CharT key) const noexcept
    {
        return m_map[lookup(static_cast<uint64_t>(key))].value;
    }

    template <typename CharT>
    const uint64_t* get_ptr(CharT key) const noexcept
    {
        return &m_map[lookup(static_cast<uint64_t>(key))].value;
    }

    template <typename CharT>
    uint64_t& operator[](CharT key) noexcept
    {
        uint32_t i = lookup(static_cast<uint64_t>(key));
        m_map[i].key = static_cast<uint64_t>(key);
        return m_map[i].value;
    }

private:
    /**
     * lookup key inside the hashmap using a similar collision resolution
     * strategy to CPython and Ruby
     */
    uint32_t lookup(uint64_t key) const noexcept
    {
        uint32_t i = key % 128;

        if (!m_map[i].value || m_map[i].key == key) return i;

        uint64_t perturb = key;
        while (true) {
            i = (static_cast<uint64_t>(i) * 5 + perturb + 1) % 128;
            if (!m_map[i].value || m_map[i].key == key) return i;

            perturb >>= 5;
        }
    }

    struct MapElem {
        uint64_t key = 0;
        uint64_t value = 0;
    };
    std::array<MapElem, 128> m_map;
};

struct PatternMatchVector {
    PatternMatchVector() : m_extendedAscii()
    {}

    template <typename InputIt>
    PatternMatchVector(const Range<InputIt>& s) : m_extendedAscii()
    {
        insert(s);
    }

    size_t size() const noexcept
    {
        return 1;
    }

    template <typename InputIt>
    void insert(const Range<InputIt>& s) noexcept
    {
        uint64_t mask = 1;
        for (const auto& ch : s) {
            insert_mask(ch, mask);
            mask <<= 1;
        }
    }

    template <typename CharT>
    void insert(CharT key, int64_t pos) noexcept
    {
        insert_mask(key, UINT64_C(1) << pos);
    }

    uint64_t get(char key) const noexcept
    {
        /** treat char as value between 0 and 127 for performance reasons */
        return m_extendedAscii[static_cast<uint8_t>(key)];
    }

    template <typename CharT>
    uint64_t get(CharT key) const noexcept
    {
        if (key >= 0 && key <= 255)
            return m_extendedAscii[static_cast<uint8_t>(key)];
        else
            return m_map.get(key);
    }

    template <typename CharT>
    uint64_t get(size_t block, CharT key) const noexcept
    {
        assert(block == 0);
        (void)block;
        return get(key);
    }

    static constexpr size_t group_size = 1;

    /**
     * all values of 1 byte character types are stored in the extended ascii table. They never require a
     * hashmap lookup and a pointer returned by get_row is valid for all following blocks
     */
    template <typename CharT>
    static constexpr bool extended_ascii_only() noexcept
    {
        return std::is_same<CharT, char>::value || std::is_same<CharT, unsigned char>::value;
    }

    template <typename CharT>
    const uint64_t* get_row(size_t block, CharT key) const noexcept
    {
        assert(block == 0);
        (void)block;
        if (key >= 0 && key <= 255)
            return &m_extendedAscii[static_cast<uint8_t>(key)];
        else
            return m_map.get_ptr(key);
    }

    const uint64_t* get_row(size_t block, char key) const noexcept
    {
        return get_row(block, static_cast<uint8_t>(key));
    }

    void insert_mask(char key, uint64_t mask) noexcept
    {
        /** treat char as value between 0 and 127 for performance reasons */
        m_extendedAscii[static_cast<uint8_t>(key)] |= mask;
    }

    template <typename CharT>
    void insert_mask(CharT key, uint64_t mask) noexcept
    {
        if (key >= 0 && key <= 255)
            m_extendedAscii[static_cast<uint8_t>(key)] |= mask;
        else
            m_map[key] |= mask;
    }

private:
    BitvectorHashmap m_map;
    std::array<uint64_t, 256> m_extendedAscii;
};

struct BlockPatternMatchVector {
    /**
     * characters outside of 0-255 are stored per group of group_size consecutive blocks:
     * a hashmap maps the character to a row holding its bitvectors for all blocks of the group.
     * The simd kernels load a whole simd vector of blocks from a single row, so group_size has to be a
     * multiple of the number of 64 bit words in a simd vector (4 for AVX2).
     */
    static constexpr size_t group_size = 4;

    /**
     * all values of 1 byte character types are stored in the extended ascii table. They never require a
     * hashmap lookup and a pointer returned by get_row is valid for all following blocks
     */
    template <typename CharT>
    static constexpr bool extended_ascii_only() noexcept
    {
        return std::is_same<CharT, char>::value || std::is_same<CharT, unsigned char>::value;
    }

    BlockPatternMatchVector() = delete;

    BlockPatternMatchVector(size_t str_len)
        : m_block_count(ceil_div(str_len, 64)), m_extendedAscii(256, m_block_count, 0)
    {}

    template <typename InputIt>
    BlockPatternMatchVector(const Range<InputIt>& s) : BlockPatternMatchVector(s.size())
    {
        insert(s);
    }

    size_t size() const noexcept
    {
        return m_block_count;
    }

    template <typename CharT>
    void insert(size_t block, CharT ch, int pos) noexcept
    {
        uint64_t mask = UINT64_C(1) << pos;
        insert_mask(block, ch, mask);
    }

    /**
     * @warning undefined behavior if iterator \p first is greater than \p last
     * @tparam InputIt
     * @param first
     * @param last
     */
    template <typename InputIt>
    void insert(const Range<InputIt>& s) noexcept
    {
        uint64_t mask = 1;
        size_t i = 0;
        for (auto iter = s.begin(); iter != s.end(); ++iter, ++i) {
            size_t block = i / 64;
            insert_mask(block, *iter, mask);
            mask = rotl(mask, 1);
        }
    }

    template <typename CharT>
    void insert_mask(size_t block, CharT key, uint64_t mask) noexcept
    {
        assert(block < size());
        if (key >= 0 && key <= 255)
            m_extendedAscii[static_cast<uint8_t>(key)][block] |= mask;
        else {
            if (m_groups.empty()) m_groups.resize(ceil_div(m_block_count, group_size));
            m_groups[block / group_size].insert_mask(static_cast<uint64_t>(key), block % group_size, mask);
        }
    }

    void insert_mask(size_t block, char key, uint64_t mask) noexcept
    {
        insert_mask(block, static_cast<uint8_t>(key), mask);
    }

    template <typename CharT>
    uint64_t get(size_t block, CharT key) const noexcept
    {
        if (key >= 0 && key <= 255)
            return m_extendedAscii[static_cast<uint8_t>(key)][block];
        else
            return group_row(block, key)[block % group_size];
    }

    uint64_t get(size_t block, char key) const noexcept
    {
        return get(block, static_cast<uint8_t>(key));
    }

    /**
     * returns a pointer p with p[i] == get(block + i, key) for all blocks block + i in the group of block
     */
    template <typename CharT>
    const uint64_t* get_row(size_t block, CharT key) const noexcept
    {
        if (key >= 0 && key <= 255)
            return &m_extendedAscii[static_cast<uint8_t>(key)][block];
        else
            return group_row(block, key) + block % group_size;
    }

    const uint64_t* get_row(size_t block, char key) const noexcept
    {
        return get_row(block, static_cast<uint8_t>(key));
    }

private:
    static const uint64_t* zero_row() noexcept
    {
        static const uint64_t zeros[group_size] = {};
        return zeros;
    }

    struct Group {
        static constexpr size_t slot_count = 128 * group_size;

        struct Slot {
            uint64_t key;
            size_t row; /* index of the row + 1, 0 marks an empty slot */
        };

        Group() : m_slots()
        {}

        size_t lookup(uint64_t key) const noexcept
        {
            size_t i = key % slot_count;
            uint64_t perturb = key;
            while (m_slots[i].row && m_slots[i].key != key) {
                i = (i * 5 + perturb + 1) % slot_count;
                perturb >>= 5;
            }
            return i;
        }

        const uint64_t* row(uint64_t key) const noexcept
        {
            const Slot& slot = m_slots[lookup(key)];
            return slot.row ? &m_rows[(slot.row - 1) * group_size] : zero_row();
        }

        void insert_mask(uint64_t key, size_t pos, uint64_t mask)
        {
            Slot& slot = m_slots[lookup(key)];
            if (!slot.row) {
                slot.key = key;
                m_rows.resize(m_rows.size() + group_size, 0);
                slot.row = m_rows.size() / group_size;
            }
            m_rows[(slot.row - 1) * group_size + pos] |= mask;
        }

        std::array<Slot, slot_count> m_slots;
        std::vector<uint64_t> m_rows;
    };

    template <typename CharT>
    const uint64_t* group_row(size_t block, CharT key) const noexcept
    {
        if (m_groups.empty()) return zero_row();
        return m_groups[block / group_size].row(static_cast<uint64_t>(key));
    }

    size_t m_block_count;
    std::vector<Group> m_groups;
    BitMatrix<uint64_t> m_extendedAscii;
};

} // namespace detail
} // namespace rapidfuzz

/* RAPIDFUZZ_LTO_HACK is used to differentiate functions between different
 * translation units to avoid warnings when using lto */
#ifndef RAPIDFUZZ_EXCLUDE_SIMD
#    if __AVX2__
#        define RAPIDFUZZ_SIMD
#        define RAPIDFUZZ_AVX2
#        define RAPIDFUZZ_LTO_HACK 0

#        include <array>
#        include <bitset>
#        include <immintrin.h>
#        include <limits>
#        include <ostream>
#        include <stdint.h>

namespace rapidfuzz {
namespace detail {
namespace simd_avx2 {

template <typename T>
class native_simd;

template <typename T>
native_simd<T> operator~(const native_simd<T>& a) noexcept;

template <>
class native_simd<uint64_t> {
public:
    using value_type = uint64_t;

    static constexpr int alignment = 32;
    static const int size = 4;
    __m256i xmm;

    native_simd() noexcept
    {}

    native_simd(__m256i val) noexcept : xmm(val)
    {}

    native_simd(uint64_t a) noexcept
    {
        xmm = _mm256_set1_epi64x(static_cast<int64_t>(a));
    }

    native_simd(const void* p) noexcept
    {
        load(p);
    }

    operator __m256i() const noexcept
    {
        return xmm;
    }

    native_simd load(const void* p) noexcept
    {
        xmm = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(p));
        return *this;
    }

    void store(uint64_t* p) const noexcept
    {
        _mm256_store_si256(reinterpret_cast<__m256i*>(p), xmm);
    }

    /* unaligned store */
    void storeu(uint64_t* p) const noexcept
    {
        _mm256_storeu_si256(reinterpret_cast<__m256i*>(p), xmm);
    }

    /* minimum of all lanes */
    uint64_t hmin() const noexcept
    {
        /* there is no 64 bit minimum before AVX512 */
        uint64_t arr[4];
        storeu(arr);
        uint64_t res = arr[0];
        for (int i = 1; i < 4; ++i)
            res = arr[i] < res ? arr[i] : res;
        return res;
    }

    native_simd operator+(const native_simd b) const noexcept
    {
        return _mm256_add_epi64(xmm, b);
    }

    native_simd& operator+=(const native_simd b) noexcept
    {
        xmm = _mm256_add_epi64(xmm, b);
        return *this;
    }

    native_simd operator-(const native_simd b) const noexcept
    {
        return _mm256_sub_epi64(xmm, b);
    }

    native_simd operator-() const noexcept
    {
        return _mm256_sub_epi64(_mm256_setzero_si256(), xmm);
    }

    native_simd& operator-=(const native_simd b) noexcept
    {
        xmm = _mm256_sub_epi64(xmm, b);
        return *this;
    }

    native_simd operator==(const native_simd& b) const noexcept
    {
        return _mm256_cmpeq_epi64(xmm, b);
    }

    native_simd operator>=(const native_simd& b) const noexcept
    {
        return ~(b > *this);
    }

    native_simd operator>(const native_simd& b) const noexcept
    {
        __m256i sign64 = native_simd<uint64_t>(0x8000000000000000);
        __m256i aflip = _mm256_xor_si256(xmm, sign64);
        __m256i bflip = _mm256_xor_si256(b, sign64);
        return _mm256_cmpgt_epi64(aflip, bflip); // signed compare
    }
};

template <>
class native_simd<uint32_t> {
public:
    using value_type = uint32_t;

    static constexpr int alignment = 32;
    static const int size = 8;
    __m256i xmm;

    native_simd() noexcept
    {}

    native_simd(__m256i val) noexcept : xmm(val)
    {}

    native_simd(uint32_t a) noexcept
    {
        xmm = _mm256_set1_epi32(static_cast<int>(a));
    }

    native_simd(const void* p) noexcept
    {
        load(p);
    }

    operator __m256i() const
    {
        return xmm;
    }

    native_simd load(const void* p) noexcept
    {
        xmm = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(p));
        return *this;
    }

    void store(uint32_t* p) const noexcept
    {
        _mm256_store_si256(reinterpret_cast<__m256i*>(p), xmm);
    }

    /* unaligned store */
    void storeu(uint32_t* p) const noexcept
    {
        _mm256_storeu_si256(reinterpret_cast<__m256i*>(p), xmm);
    }

    /* minimum of all lanes */
    uint32_t hmin() const noexcept
    {
        __m128i x = _mm_min_epu32(_mm256_castsi256_si128(xmm), _mm256_extracti128_si256(xmm, 1));
        x = _mm_min_epu32(x, _mm_srli_si128(x, 8));
        x = _mm_min_epu32(x, _mm_srli_si128(x, 4));
        return static_cast<uint32_t>(_mm_cvtsi128_si32(x));
    }

    native_simd max(const native_simd& b) const noexcept
    {
        return _mm256_max_epu32(xmm, b);
    }

    /* Moves every lane down by one position: result[i] = a[i + 1], and the last lane is the first lane of
     * carry. Chaining it through several vectors shifts a longer array by one element. */
    native_simd shift_down(const native_simd& carry) const noexcept
    {
        __m256i t = _mm256_permute2x128_si256(xmm, carry, 0x21);
        return _mm256_alignr_epi8(t, xmm, 4);
    }

    native_simd operator+(const native_simd b) const noexcept
    {
        return _mm256_add_epi32(xmm, b);
    }

    native_simd& operator+=(const native_simd b) noexcept
    {
        xmm = _mm256_add_epi32(xmm, b);
        return *this;
    }

    native_simd operator-() const noexcept
    {
        return _mm256_sub_epi32(_mm256_setzero_si256(), xmm);
    }

    native_simd operator-(const native_simd b) const noexcept
    {
        return _mm256_sub_epi32(xmm, b);
    }

    native_simd& operator-=(const native_simd b) noexcept
    {
        xmm = _mm256_sub_epi32(xmm, b);
        return *this;
    }

    native_simd operator==(const native_simd& b) const noexcept
    {
        return _mm256_cmpeq_epi32(xmm, b);
    }

    native_simd operator>=(const native_simd& b) const noexcept
    {
        return _mm256_cmpeq_epi32(_mm256_max_epu32(xmm, b), xmm); // a == max(a,b)
    }

    native_simd operator>(const native_simd& b) const noexcept
    {
        __m256i signbit = _mm256_set1_epi32(static_cast<int32_t>(0x80000000));
        __m256i a1 = _mm256_xor_si256(xmm, signbit);
        __m256i b1 = _mm256_xor_si256(b, signbit);
        return _mm256_cmpgt_epi32(a1, b1); // signed compare
    }
};

template <>
class native_simd<uint16_t> {
public:
    using value_type = uint16_t;

    static constexpr int alignment = 32;
    static const int size = 16;
    __m256i xmm;

    native_simd() noexcept
    {}

    native_simd(__m256i val) : xmm(val)
    {}

    native_simd(uint16_t a) noexcept
    {
        xmm = _mm256_set1_epi16(static_cast<short>(a));
    }

    native_simd(const void* p) noexcept
    {
        load(p);
    }

    operator __m256i() const noexcept
    {
        return xmm;
    }

    native_simd load(const void* p) noexcept
    {
        xmm = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(p));
        return *this;
    }

    void store(uint16_t* p) const noexcept
    {
        _mm256_store_si256(reinterpret_cast<__m256i*>(p), xmm);
    }

    /* unaligned store */
    void storeu(uint16_t* p) const noexcept
    {
        _mm256_storeu_si256(reinterpret_cast<__m256i*>(p), xmm);
    }

    /* minimum of all lanes */
    uint16_t hmin() const noexcept
    {
        __m128i x = _mm_min_epu16(_mm256_castsi256_si128(xmm), _mm256_extracti128_si256(xmm, 1));
        return static_cast<uint16_t>(_mm_cvtsi128_si32(_mm_minpos_epu16(x)) & 0xFFFF);
    }

    native_simd max(const native_simd& b) const noexcept
    {
        return _mm256_max_epu16(xmm, b);
    }

    /* Moves every lane down by one position: result[i] = a[i + 1], and the last lane is the first lane of
     * carry. Chaining it through several vectors shifts a longer array by one element. */
    native_simd shift_down(const native_simd& carry) const noexcept
    {
        __m256i t = _mm256_permute2x128_si256(xmm, carry, 0x21); // [a.high, carry.low]
        return _mm256_alignr_epi8(t, xmm, 2);
    }

    native_simd operator+(const native_simd b) const noexcept
    {
        return _mm256_add_epi16(xmm, b);
    }

    native_simd& operator+=(const native_simd b) noexcept
    {
        xmm = _mm256_add_epi16(xmm, b);
        return *this;
    }

    native_simd operator-(const native_simd b) const noexcept
    {
        return _mm256_sub_epi16(xmm, b);
    }

    native_simd operator-() const noexcept
    {
        return _mm256_sub_epi16(_mm256_setzero_si256(), xmm);
    }

    native_simd& operator-=(const native_simd b) noexcept
    {
        xmm = _mm256_sub_epi16(xmm, b);
        return *this;
    }

    native_simd operator==(const native_simd& b) const noexcept
    {
        return _mm256_cmpeq_epi16(xmm, b);
    }

    native_simd operator>=(const native_simd& b) const noexcept
    {
        return _mm256_cmpeq_epi16(_mm256_max_epu16(xmm, b), xmm); // a == max(a,b)
    }

    native_simd operator>(const native_simd& b) const noexcept
    {
        return ~(b >= *this);
    }
};

template <>
class native_simd<uint8_t> {
public:
    using value_type = uint8_t;

    static constexpr int alignment = 32;
    static const int size = 32;
    __m256i xmm;

    native_simd() noexcept
    {}

    native_simd(__m256i val) noexcept : xmm(val)
    {}

    native_simd(uint8_t a) noexcept
    {
        xmm = _mm256_set1_epi8(static_cast<char>(a));
    }

    native_simd(const void* p) noexcept
    {
        load(p);
    }

    operator __m256i() const noexcept
    {
        return xmm;
    }

    native_simd load(const void* p) noexcept
    {
        xmm = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(p));
        return *this;
    }

    void store(uint8_t* p) const noexcept
    {
        _mm256_store_si256(reinterpret_cast<__m256i*>(p), xmm);
    }

    /* unaligned store */
    void storeu(uint8_t* p) const noexcept
    {
        _mm256_storeu_si256(reinterpret_cast<__m256i*>(p), xmm);
    }

    /* minimum of all lanes */
    uint8_t hmin() const noexcept
    {
        __m128i x = _mm_min_epu8(_mm256_castsi256_si128(xmm), _mm256_extracti128_si256(xmm, 1));
        x = _mm_min_epu8(x, _mm_srli_si128(x, 8));
        x = _mm_min_epu8(x, _mm_srli_si128(x, 4));
        x = _mm_min_epu8(x, _mm_srli_si128(x, 2));
        x = _mm_min_epu8(x, _mm_srli_si128(x, 1));
        return static_cast<uint8_t>(_mm_cvtsi128_si32(x) & 0xFF);
    }

    native_simd operator+(const native_simd b) const noexcept
    {
        return _mm256_add_epi8(xmm, b);
    }

    native_simd& operator+=(const native_simd b) noexcept
    {
        xmm = _mm256_add_epi8(xmm, b);
        return *this;
    }

    native_simd operator-(const native_simd b) const noexcept
    {
        return _mm256_sub_epi8(xmm, b);
    }

    native_simd operator-() const noexcept
    {
        return _mm256_sub_epi8(_mm256_setzero_si256(), xmm);
    }

    native_simd& operator-=(const native_simd b) noexcept
    {
        xmm = _mm256_sub_epi8(xmm, b);
        return *this;
    }

    native_simd operator==(const native_simd& b) const noexcept
    {
        return _mm256_cmpeq_epi8(xmm, b);
    }

    native_simd operator>=(const native_simd& b) const noexcept
    {
        return _mm256_cmpeq_epi8(_mm256_max_epu8(xmm, b), xmm); // a == max(a,b)
    }

    native_simd operator>(const native_simd& b) const noexcept
    {
        return ~(b >= *this);
    }
};

template <typename T>
std::ostream& operator<<(std::ostream& os, const native_simd<T>& a)
{
    alignas(native_simd<T>::alignment) std::array<T, native_simd<T>::size> res;
    a.store(&res[0]);

    for (size_t i = res.size() - 1; i != 0; i--)
        os << std::bitset<std::numeric_limits<T>::digits>(res[i]) << "|";

    os << std::bitset<std::numeric_limits<T>::digits>(res[0]);
    return os;
}

template <typename T>
__m256i hadd_impl(__m256i x) noexcept;

template <>
inline __m256i hadd_impl<uint8_t>(__m256i x) noexcept
{
    return x;
}

template <>
inline __m256i hadd_impl<uint16_t>(__m256i x) noexcept
{
    const __m256i mask = _mm256_set1_epi16(0x001f);
    __m256i y = _mm256_srli_si256(x, 1);
    x = _mm256_add_epi16(x, y);
    return _mm256_and_si256(x, mask);
}

template <>
inline __m256i hadd_impl<uint32_t>(__m256i x) noexcept
{
    const __m256i mask = _mm256_set1_epi32(0x0000003F);
    x = hadd_impl<uint16_t>(x);
    __m256i y = _mm256_srli_si256(x, 2);
    x = _mm256_add_epi32(x, y);
    return _mm256_and_si256(x, mask);
}

template <>
inline __m256i hadd_impl<uint64_t>(__m256i x) noexcept
{
    return _mm256_sad_epu8(x, _mm256_setzero_si256());
}

/* based on the paper `Faster Population Counts Using AVX2 Instructions` */
template <typename T>
native_simd<T> popcount_impl(const native_simd<T>& v) noexcept
{
    __m256i lookup = _mm256_setr_epi8(0, 1, 1, 2, 1, 2, 2, 3, 1, 2, 2, 3, 2, 3, 3, 4, 0, 1, 1, 2, 1, 2, 2, 3,
                                      1, 2, 2, 3, 2, 3, 3, 4);
    const __m256i low_mask = _mm256_set1_epi8(0x0F);
    __m256i lo = _mm256_and_si256(v, low_mask);
    __m256i hi = _mm256_and_si256(_mm256_srli_epi32(v, 4), low_mask);
    __m256i popcnt1 = _mm256_shuffle_epi8(lookup, lo);
    __m256i popcnt2 = _mm256_shuffle_epi8(lookup, hi);
    __m256i total = _mm256_add_epi8(popcnt1, popcnt2);
    return hadd_impl<T>(total);
}

template <typename T>
std::array<T, native_simd<T>::size> popcount(const native_simd<T>& a) noexcept
{
    alignas(native_simd<T>::alignment) std::array<T, native_simd<T>::size> res;
    popcount_impl(a).store(&res[0]);
    return res;
}

// function andnot: a & ~ b
template <typename T>
native_simd<T> andnot(const native_simd<T>& a, const native_simd<T>& b)
{
    return _mm256_andnot_si256(b, a);
}

template <typename T>
static inline native_simd<T> operator!=(const native_simd<T>& a, const native_simd<T>& b) noexcept
{
    return ~(a == b);
}

static inline native_simd<uint8_t> operator<<(const native_simd<uint8_t>& a, int b) noexcept
{
    char mask = static_cast<char>(0xFF >> b);
    __m256i am = _mm256_and_si256(a, _mm256_set1_epi8(mask));
    return _mm256_slli_epi16(am, b);
}

static inline native_simd<uint16_t> operator<<(const native_simd<uint16_t>& a, int b) noexcept
{
    return _mm256_slli_epi16(a, b);
}

static inline native_simd<uint32_t> operator<<(const native_simd<uint32_t>& a, int b) noexcept
{
    return _mm256_slli_epi32(a, b);
}

static inline native_simd<uint64_t> operator<<(const native_simd<uint64_t>& a, int b) noexcept
{
    return _mm256_slli_epi64(a, b);
}

static inline native_simd<uint8_t> operator>>(const native_simd<uint8_t>& a, int b) noexcept
{
    char mask = static_cast<char>(0xFF << b);
    __m256i am = _mm256_and_si256(a, _mm256_set1_epi8(mask));
    return _mm256_srli_epi16(am, b);
}

static inline native_simd<uint16_t> operator>>(const native_simd<uint16_t>& a, int b) noexcept
{
    return _mm256_srli_epi16(a, b);
}

static inline native_simd<uint32_t> operator>>(const native_simd<uint32_t>& a, int b) noexcept
{
    return _mm256_srli_epi32(a, b);
}

static inline native_simd<uint64_t> operator>>(const native_simd<uint64_t>& a, int b) noexcept
{
    return _mm256_srli_epi64(a, b);
}

template <typename T>
native_simd<T> operator&(const native_simd<T>& a, const native_simd<T>& b) noexcept
{
    return _mm256_and_si256(a, b);
}

template <typename T>
native_simd<T> operator&=(native_simd<T>& a, const native_simd<T>& b) noexcept
{
    a = a & b;
    return a;
}

template <typename T>
native_simd<T> operator|(const native_simd<T>& a, const native_simd<T>& b) noexcept
{
    return _mm256_or_si256(a, b);
}

template <typename T>
native_simd<T> operator|=(native_simd<T>& a, const native_simd<T>& b) noexcept
{
    a = a | b;
    return a;
}

template <typename T>
native_simd<T> operator^(const native_simd<T>& a, const native_simd<T>& b) noexcept
{
    return _mm256_xor_si256(a, b);
}

template <typename T>
native_simd<T> operator^=(native_simd<T>& a, const native_simd<T>& b) noexcept
{
    a = a ^ b;
    return a;
}

template <typename T>
native_simd<T> operator~(const native_simd<T>& a) noexcept
{
    return _mm256_xor_si256(a, _mm256_set1_epi32(-1));
}

template <typename T>
static inline native_simd<T> operator<=(const native_simd<T>& a, const native_simd<T>& b) noexcept
{
    return b >= a;
}

template <typename T>
static inline native_simd<T> operator<(const native_simd<T>& a, const native_simd<T>& b) noexcept
{
    return b > a;
}

template <typename T>
static inline native_simd<T> max8(const native_simd<T>& a, const native_simd<T>& b) noexcept
{
    return _mm256_max_epu8(a, b);
}

template <typename T>
static inline native_simd<T> min8(const native_simd<T>& a, const native_simd<T>& b) noexcept
{
    return _mm256_min_epu8(a, b);
}

template <typename T>
static inline native_simd<T> min16(const native_simd<T>& a, const native_simd<T>& b) noexcept
{
    return _mm256_min_epu16(a, b);
}

template <typename T>
static inline native_simd<T> min32(const native_simd<T>& a, const native_simd<T>& b) noexcept
{
    return _mm256_min_epu32(a, b);
}

/* taken from https://stackoverflow.com/a/51807800 */
static inline native_simd<uint8_t> sllv(const native_simd<uint8_t>& a,
                                        const native_simd<uint8_t>& count_) noexcept
{
    __m256i mask_hi = _mm256_set1_epi32(static_cast<int32_t>(0xFF00FF00));
    __m256i multiplier_lut = _mm256_set_epi8(0, 0, 0, 0, 0, 0, 0, 0, char(-128), 64, 32, 16, 8, 4, 2, 1, 0, 0,
                                             0, 0, 0, 0, 0, 0, char(-128), 64, 32, 16, 8, 4, 2, 1);

    __m256i count_sat =
        _mm256_min_epu8(count_, _mm256_set1_epi8(8)); /* AVX shift counts are not masked. So a_i << n_i = 0
                                                         for n_i >= 8. count_sat is always less than 9.*/
    __m256i multiplier = _mm256_shuffle_epi8(
        multiplier_lut, count_sat); /* Select the right multiplication factor in the lookup table. */
    __m256i x_lo = _mm256_mullo_epi16(a, multiplier); /* Unfortunately _mm256_mullo_epi8 doesn't exist. Split
                                                         the 16 bit elements in a high and low part. */

    __m256i multiplier_hi = _mm256_srli_epi16(multiplier, 8); /* The multiplier of the high bits. */
    __m256i a_hi = _mm256_and_si256(a, mask_hi);              /* Mask off the low bits.              */
    __m256i x_hi = _mm256_mullo_epi16(a_hi, multiplier_hi);
    __m256i x = _mm256_blendv_epi8(x_lo, x_hi, mask_hi); /* Merge the high and low part. */
    return x;
}

/* taken from https://stackoverflow.com/a/51805592 */
static inline native_simd<uint16_t> sllv(const native_simd<uint16_t>& a,
                                         const native_simd<uint16_t>& count) noexcept
{
    const __m256i mask = _mm256_set1_epi32(static_cast<int32_t>(0xFFFF0000));
    __m256i low_half = _mm256_sllv_epi32(a, _mm256_andnot_si256(mask, count));
    __m256i high_half = _mm256_sllv_epi32(_mm256_and_si256(mask, a), _mm256_srli_epi32(count, 16));
    return _mm256_blend_epi16(low_half, high_half, 0xAA);
}

static inline native_simd<uint32_t> sllv(const native_simd<uint32_t>& a,
                                         const native_simd<uint32_t>& count) noexcept
{
    return _mm256_sllv_epi32(a, count);
}

static inline native_simd<uint64_t> sllv(const native_simd<uint64_t>& a,
                                         const native_simd<uint64_t>& count) noexcept
{
    return _mm256_sllv_epi64(a, count);
}

/* Result of comparing two native_simd<uint8_t> as bitmask */
class lane_bits {
public:
    explicit lane_bits(const native_simd<uint8_t>& a) noexcept
    {
        bits = static_cast<uint32_t>(_mm256_movemask_epi8(a));
    }

    lane_bits operator~() const noexcept
    {
        return lane_bits(~bits);
    }

    bool any() const noexcept
    {
        return bits != 0;
    }

    /* index of the first set lane, the mask must not be empty */
    size_t first_set() const noexcept
    {
        return countr_zero(bits);
    }

    /* index of the last set lane, the mask must not be empty */
    size_t last_set() const noexcept
    {
        return 31 - countl_zero(bits);
    }

private:
    explicit lane_bits(uint32_t b) noexcept : bits(b)
    {}

    uint32_t bits;
};

} // namespace simd_avx2
} // namespace detail
} // namespace rapidfuzz

#    elif (defined(_M_AMD64) || defined(_M_X64)) || defined(__SSE2__)
#        define RAPIDFUZZ_SIMD
#        define RAPIDFUZZ_SSE2
#        define RAPIDFUZZ_LTO_HACK 1

#        include <array>
#        include <bitset>
#        include <emmintrin.h>
#        include <limits>
#        include <ostream>
#        include <stdint.h>

namespace rapidfuzz {
namespace detail {
namespace simd_sse2 {

template <typename T>
class native_simd;

template <typename T>
native_simd<T> operator~(const native_simd<T>& a) noexcept;

template <>
class native_simd<uint64_t> {
public:
    static constexpr int alignment = 16;
    static const int size = 2;
    __m128i xmm;

    native_simd() noexcept
    {}

    native_simd(__m128i val) noexcept : xmm(val)
    {}

    native_simd(uint64_t a) noexcept
    {
        xmm = _mm_set1_epi64x(static_cast<int64_t>(a));
    }

    native_simd(const void* p) noexcept
    {
        load(p);
    }

    operator __m128i() const noexcept
    {
        return xmm;
    }

    native_simd load(const void* p) noexcept
    {
        xmm = _mm_loadu_si128(reinterpret_cast<const __m128i*>(p));
        return *this;
    }

    void store(uint64_t* p) const noexcept
    {
        _mm_store_si128(reinterpret_cast<__m128i*>(p), xmm);
    }

    /* unaligned store */
    void storeu(uint64_t* p) const noexcept
    {
        _mm_storeu_si128(reinterpret_cast<__m128i*>(p), xmm);
    }

    /* minimum of all lanes */
    uint64_t hmin() const noexcept
    {
        /* there is no 64 bit minimum before AVX512 */
        uint64_t arr[2];
        storeu(arr);
        return arr[1] < arr[0] ? arr[1] : arr[0];
    }

    native_simd operator+(const native_simd b) const noexcept
    {
        return _mm_add_epi64(xmm, b);
    }

    native_simd& operator+=(const native_simd b) noexcept
    {
        xmm = _mm_add_epi64(xmm, b);
        return *this;
    }

    native_simd operator-(const native_simd b) const noexcept
    {
        return _mm_sub_epi64(xmm, b);
    }

    native_simd operator-() const noexcept
    {
        return _mm_sub_epi64(_mm_setzero_si128(), xmm);
    }

    native_simd& operator-=(const native_simd b) noexcept
    {
        xmm = _mm_sub_epi64(xmm, b);
        return *this;
    }

    native_simd operator==(const native_simd& b) const noexcept
    {
        // no 64 compare instruction. Do two 32 bit compares
        __m128i com32 = _mm_cmpeq_epi32(xmm, b);         // 32 bit compares
        __m128i com32s = _mm_shuffle_epi32(com32, 0xB1); // swap low and high dwords
        __m128i test = _mm_and_si128(com32, com32s);     // low & high
        __m128i teste = _mm_srai_epi32(test, 31);        // extend sign bit to 32 bits
        __m128i testee = _mm_shuffle_epi32(teste, 0xF5); // extend sign bit to 64 bits
        return testee;
    }

    native_simd operator>=(const native_simd& b) const noexcept
    {
        return ~(b > *this);
    }

    native_simd operator>(const native_simd& b) const noexcept
    {
        __m128i sign32 = _mm_set1_epi32(static_cast<int32_t>(0x80000000)); // sign bit of each dword
        __m128i aflip = _mm_xor_si128(xmm, sign32);        // a with sign bits flipped to use signed compare
        __m128i bflip = _mm_xor_si128(b, sign32);          // b with sign bits flipped to use signed compare
        __m128i equal = _mm_cmpeq_epi32(xmm, b);           // a == b, dwords
        __m128i bigger = _mm_cmpgt_epi32(aflip, bflip);    // a > b, dwords
        __m128i biggerl = _mm_shuffle_epi32(bigger, 0xA0); // a > b, low dwords copied to high dwords
        __m128i eqbig = _mm_and_si128(equal, biggerl);     // high part equal and low part bigger
        __m128i hibig =
            _mm_or_si128(bigger, eqbig); // high part bigger or high part equal and low part bigger
        __m128i big = _mm_shuffle_epi32(hibig, 0xF5); // result copied to low part
        return big;
    }
};

template <>
class native_simd<uint32_t> {
public:
    static constexpr int alignment = 16;
    static const int size = 4;
    __m128i xmm;

    native_simd() noexcept
    {}

    native_simd(__m128i val) noexcept : xmm(val)
    {}

    native_simd(uint32_t a) noexcept
    {
        xmm = _mm_set1_epi32(static_cast<int>(a));
    }

    native_simd(const void* p) noexcept
    {
        load(p);
    }

    operator __m128i() const noexcept
    {
        return xmm;
    }

    native_simd load(const void* p) noexcept
    {
        xmm = _mm_loadu_si128(reinterpret_cast<const __m128i*>(p));
        return *this;
    }

    void store(uint32_t* p) const noexcept
    {
        _mm_store_si128(reinterpret_cast<__m128i*>(p), xmm);
    }

    /* unaligned store */
    void storeu(uint32_t* p) const noexcept
    {
        _mm_storeu_si128(reinterpret_cast<__m128i*>(p), xmm);
    }

    /* minimum of all lanes */
    uint32_t hmin() const noexcept
    {
        /* there is no 32 bit minimum before SSE4.1 */
        uint32_t arr[4];
        storeu(arr);
        uint32_t res = arr[0];
        for (int i = 1; i < 4; ++i)
            res = arr[i] < res ? arr[i] : res;
        return res;
    }

    native_simd operator+(const native_simd b) const noexcept
    {
        return _mm_add_epi32(xmm, b);
    }

    native_simd& operator+=(const native_simd b) noexcept
    {
        xmm = _mm_add_epi32(xmm, b);
        return *this;
    }

    native_simd operator-(const native_simd b) const noexcept
    {
        return _mm_sub_epi32(xmm, b);
    }

    native_simd operator-() const noexcept
    {
        return _mm_sub_epi32(_mm_setzero_si128(), xmm);
    }

    native_simd& operator-=(const native_simd b) noexcept
    {
        xmm = _mm_sub_epi32(xmm, b);
        return *this;
    }

    native_simd operator==(const native_simd& b) const noexcept
    {
        return _mm_cmpeq_epi32(xmm, b);
    }

    native_simd operator>=(const native_simd& b) const noexcept
    {
        /* sse4.1 */
#        if 0
        return (Vec4ib)_mm_cmpeq_epi32(_mm_max_epu32(xmm, b), xmm); // a == max(a,b)
#        endif

        return ~(b > *this);
    }

    native_simd operator>(const native_simd& b) const noexcept
    {
        __m128i signbit = _mm_set1_epi32(static_cast<int32_t>(0x80000000));
        __m128i a1 = _mm_xor_si128(xmm, signbit);
        __m128i b1 = _mm_xor_si128(b, signbit);
        return _mm_cmpgt_epi32(a1, b1); // signed compare
    }
};

template <>
class native_simd<uint16_t> {
public:
    static constexpr int alignment = 16;
    static const int size = 8;
    __m128i xmm;

    native_simd() noexcept
    {}

    native_simd(__m128i val) noexcept : xmm(val)
    {}

    native_simd(uint16_t a) noexcept
    {
        xmm = _mm_set1_epi16(static_cast<short>(a));
    }

    native_simd(const void* p) noexcept
    {
        load(p);
    }

    operator __m128i() const noexcept
    {
        return xmm;
    }

    native_simd load(const void* p) noexcept
    {
        xmm = _mm_loadu_si128(reinterpret_cast<const __m128i*>(p));
        return *this;
    }

    void store(uint16_t* p) const noexcept
    {
        _mm_store_si128(reinterpret_cast<__m128i*>(p), xmm);
    }

    /* unaligned store */
    void storeu(uint16_t* p) const noexcept
    {
        _mm_storeu_si128(reinterpret_cast<__m128i*>(p), xmm);
    }

    /* minimum of all lanes */
    uint16_t hmin() const noexcept
    {
        /* SSE2 only has a signed 16 bit minimum, so flip the sign bit */
        const __m128i bias = _mm_set1_epi16(static_cast<short>(0x8000));
        __m128i x = _mm_xor_si128(xmm, bias);
        x = _mm_min_epi16(x, _mm_srli_si128(x, 8));
        x = _mm_min_epi16(x, _mm_srli_si128(x, 4));
        x = _mm_min_epi16(x, _mm_srli_si128(x, 2));
        return static_cast<uint16_t>(_mm_cvtsi128_si32(_mm_xor_si128(x, bias)) & 0xFFFF);
    }

    native_simd operator+(const native_simd b) const noexcept
    {
        return _mm_add_epi16(xmm, b);
    }

    native_simd& operator+=(const native_simd b) noexcept
    {
        xmm = _mm_add_epi16(xmm, b);
        return *this;
    }

    native_simd operator-(const native_simd b) const noexcept
    {
        return _mm_sub_epi16(xmm, b);
    }

    native_simd operator-() const noexcept
    {
        return _mm_sub_epi16(_mm_setzero_si128(), xmm);
    }

    native_simd& operator-=(const native_simd b) noexcept
    {
        xmm = _mm_sub_epi16(xmm, b);
        return *this;
    }

    native_simd operator==(const native_simd& b) const noexcept
    {
        return _mm_cmpeq_epi16(xmm, b);
    }

    native_simd operator>=(const native_simd& b) const noexcept
    {
        /* sse4.1 */
#        if 0
        return _mm_cmpeq_epi16(_mm_max_epu16(xmm, b), xmm); // a == max(a,b)
#        endif

        __m128i s = _mm_subs_epu16(b, xmm);             // b-a, saturated
        return _mm_cmpeq_epi16(s, _mm_setzero_si128()); // s == 0
    }

    native_simd operator>(const native_simd& b) const noexcept
    {
        return ~(b >= *this);
    }
};

template <>
class native_simd<int16_t> {
public:
    static constexpr int alignment = 16;
    static const int size = 8;
    __m128i xmm;

    native_simd() noexcept
    {}

    native_simd(__m128i val) noexcept : xmm(val)
    {}

    native_simd(int16_t a) noexcept : xmm(_mm_set1_epi16(a))
    {}

    native_simd(const void* p) noexcept
    {
        load(p);
    }

    operator __m128i() const noexcept
    {
        return xmm;
    }

    native_simd load(const void* p) noexcept
    {
        xmm = _mm_loadu_si128(reinterpret_cast<const __m128i*>(p));
        return *this;
    }

    void store(int16_t* p) const noexcept
    {
        _mm_store_si128(reinterpret_cast<__m128i*>(p), xmm);
    }

    /* unaligned store */
    void storeu(int16_t* p) const noexcept
    {
        _mm_storeu_si128(reinterpret_cast<__m128i*>(p), xmm);
    }

    native_simd max(const native_simd& b) const noexcept
    {
        return _mm_max_epi16(xmm, b);
    }

    /* Moves every lane down by one position: result[i] = a[i + 1], and the last lane is the first lane of
     * carry. Chaining it through several vectors shifts a longer array by one element. */
    native_simd shift_down(const native_simd& carry) const noexcept
    {
        return _mm_or_si128(_mm_srli_si128(xmm, 2), _mm_slli_si128(carry, 14));
    }

    native_simd operator+(const native_simd b) const noexcept
    {
        return _mm_add_epi16(xmm, b);
    }

    native_simd& operator+=(const native_simd b) noexcept
    {
        xmm = _mm_add_epi16(xmm, b);
        return *this;
    }

    native_simd operator-(const native_simd b) const noexcept
    {
        return _mm_sub_epi16(xmm, b);
    }

    native_simd operator==(const native_simd& b) const noexcept
    {
        return _mm_cmpeq_epi16(xmm, b);
    }

    native_simd operator>=(const native_simd& b) const noexcept
    {
        return ~(b > *this);
    }

    native_simd operator>(const native_simd& b) const noexcept
    {
        return _mm_cmpgt_epi16(xmm, b);
    }
};

template <>
class native_simd<int32_t> {
public:
    static constexpr int alignment = 16;
    static const int size = 4;
    __m128i xmm;

    native_simd() noexcept
    {}

    native_simd(__m128i val) noexcept : xmm(val)
    {}

    native_simd(int32_t a) noexcept : xmm(_mm_set1_epi32(a))
    {}

    native_simd(const void* p) noexcept
    {
        load(p);
    }

    operator __m128i() const noexcept
    {
        return xmm;
    }

    native_simd load(const void* p) noexcept
    {
        xmm = _mm_loadu_si128(reinterpret_cast<const __m128i*>(p));
        return *this;
    }

    void store(int32_t* p) const noexcept
    {
        _mm_store_si128(reinterpret_cast<__m128i*>(p), xmm);
    }

    /* unaligned store */
    void storeu(int32_t* p) const noexcept
    {
        _mm_storeu_si128(reinterpret_cast<__m128i*>(p), xmm);
    }

    native_simd max(const native_simd& b) const noexcept
    {
        /* pmaxsd is SSE4.1 */
        __m128i gt = _mm_cmpgt_epi32(xmm, b);
        return _mm_or_si128(_mm_and_si128(gt, xmm), _mm_andnot_si128(gt, b));
    }

    /* Moves every lane down by one position: result[i] = a[i + 1], and the last lane is the first lane of
     * carry. Chaining it through several vectors shifts a longer array by one element. */
    native_simd shift_down(const native_simd& carry) const noexcept
    {
        return _mm_or_si128(_mm_srli_si128(xmm, 4), _mm_slli_si128(carry, 12));
    }

    native_simd operator+(const native_simd b) const noexcept
    {
        return _mm_add_epi32(xmm, b);
    }

    native_simd& operator+=(const native_simd b) noexcept
    {
        xmm = _mm_add_epi32(xmm, b);
        return *this;
    }

    native_simd operator-(const native_simd b) const noexcept
    {
        return _mm_sub_epi32(xmm, b);
    }

    native_simd operator==(const native_simd& b) const noexcept
    {
        return _mm_cmpeq_epi32(xmm, b);
    }

    native_simd operator>=(const native_simd& b) const noexcept
    {
        return ~(b > *this);
    }

    native_simd operator>(const native_simd& b) const noexcept
    {
        return _mm_cmpgt_epi32(xmm, b);
    }
};

template <>
class native_simd<uint8_t> {
public:
    static constexpr int alignment = 16;
    static const int size = 16;
    __m128i xmm;

    native_simd() noexcept
    {}

    native_simd(__m128i val) noexcept : xmm(val)
    {}

    native_simd(uint8_t a) noexcept
    {
        xmm = _mm_set1_epi8(static_cast<char>(a));
    }

    native_simd(const void* p) noexcept
    {
        load(p);
    }

    operator __m128i() const noexcept
    {
        return xmm;
    }

    native_simd load(const void* p) noexcept
    {
        xmm = _mm_loadu_si128(reinterpret_cast<const __m128i*>(p));
        return *this;
    }

    void store(uint8_t* p) const noexcept
    {
        _mm_store_si128(reinterpret_cast<__m128i*>(p), xmm);
    }

    /* unaligned store */
    void storeu(uint8_t* p) const noexcept
    {
        _mm_storeu_si128(reinterpret_cast<__m128i*>(p), xmm);
    }

    /* minimum of all lanes */
    uint8_t hmin() const noexcept
    {
        __m128i x = xmm;
        x = _mm_min_epu8(x, _mm_srli_si128(x, 8));
        x = _mm_min_epu8(x, _mm_srli_si128(x, 4));
        x = _mm_min_epu8(x, _mm_srli_si128(x, 2));
        x = _mm_min_epu8(x, _mm_srli_si128(x, 1));
        return static_cast<uint8_t>(_mm_cvtsi128_si32(x) & 0xFF);
    }

    native_simd operator+(const native_simd b) const noexcept
    {
        return _mm_add_epi8(xmm, b);
    }

    native_simd& operator+=(const native_simd b) noexcept
    {
        xmm = _mm_add_epi8(xmm, b);
        return *this;
    }

    native_simd operator-(const native_simd b) const noexcept
    {
        return _mm_sub_epi8(xmm, b);
    }

    native_simd operator-() const noexcept
    {
        return _mm_sub_epi8(_mm_setzero_si128(), xmm);
    }

    native_simd& operator-=(const native_simd b) noexcept
    {
        xmm = _mm_sub_epi8(xmm, b);
        return *this;
    }

    native_simd operator==(const native_simd& b) const noexcept
    {
        return _mm_cmpeq_epi8(xmm, b);
    }

    native_simd operator>=(const native_simd& b) const noexcept
    {
        return _mm_cmpeq_epi8(_mm_max_epu8(xmm, b), xmm); // a == max(a,b)
    }

    native_simd operator>(const native_simd& b) const noexcept
    {
        return ~(b >= *this);
    }
};

template <typename T>
std::ostream& operator<<(std::ostream& os, const native_simd<T>& a)
{
    alignas(native_simd<T>::alignment) std::array<T, native_simd<T>::size> res;
    a.store(&res[0]);

    for (size_t i = res.size() - 1; i != 0; i--)
        os << std::bitset<std::numeric_limits<T>::digits>(res[i]) << "|";

    os << std::bitset<std::numeric_limits<T>::digits>(res[0]);
    return os;
}

template <typename T>
__m128i hadd_impl(__m128i x) noexcept;

template <>
inline __m128i hadd_impl<uint8_t>(__m128i x) noexcept
{
    return x;
}

template <>
inline __m128i hadd_impl<uint16_t>(__m128i x) noexcept
{
    const __m128i mask = _mm_set1_epi16(0x001f);
    __m128i y = _mm_srli_si128(x, 1);
    x = _mm_add_epi16(x, y);
    return _mm_and_si128(x, mask);
}

template <>
inline __m128i hadd_impl<uint32_t>(__m128i x) noexcept
{
    const __m128i mask = _mm_set1_epi32(0x0000003f);
    x = hadd_impl<uint16_t>(x);
    __m128i y = _mm_srli_si128(x, 2);
    x = _mm_add_epi32(x, y);
    return _mm_and_si128(x, mask);
}

template <>
inline __m128i hadd_impl<uint64_t>(__m128i x) noexcept
{
    return _mm_sad_epu8(x, _mm_setzero_si128());
}

template <typename T>
native_simd<T> popcount_impl(const native_simd<T>& v) noexcept
{
    const __m128i m1 = _mm_set1_epi8(0x55);
    const __m128i m2 = _mm_set1_epi8(0x33);
    const __m128i m3 = _mm_set1_epi8(0x0F);

    /* Note: if we returned x here it would be like _mm_popcnt_epi1(x) */
    __m128i y;
    __m128i x = v;
    /* add even and odd bits*/
    y = _mm_srli_epi64(x, 1); // put even bits in odd place
    y = _mm_and_si128(y, m1); // mask out the even bits (0x55)
    x = _mm_subs_epu8(x, y);  // shortcut to mask even bits and add
    /* if we just returned x here it would be like popcnt_epi2(x) */
    /* now add the half nibbles */
    y = _mm_srli_epi64(x, 2); // move half nibbles in place to add
    y = _mm_and_si128(y, m2); // mask off the extra half nibbles (0x0f)
    x = _mm_and_si128(x, m2); // ditto
    x = _mm_adds_epu8(x, y);  // totals are a maximum of 5 bits (0x1f)
    /* if we just returned x here it would be like popcnt_epi4(x) */
    /* now add the nibbles */
    y = _mm_srli_epi64(x, 4); // move nibbles in place to add
    x = _mm_adds_epu8(x, y);  // totals are a maximum of 6 bits (0x3f)
    x = _mm_and_si128(x, m3); // mask off the extra bits

    /* todo use when sse3 available
    __m128i lookup = _mm_setr_epi8(0, 1, 1, 2, 1, 2, 2, 3, 1, 2, 2, 3, 2, 3, 3, 4);
    const __m128i low_mask = _mm_set1_epi8(0x0F);
    __m128i lo = _mm_and_si128(v, low_mask);
    __m128i hi = _mm_and_si256(_mm_srli_epi32(v, 4), low_mask);
    __m128i popcnt1 = _mm_shuffle_epi8(lookup, lo);
    __m128i popcnt2 = _mm_shuffle_epi8(lookup, hi);
    __m128i total = _mm_add_epi8(popcnt1, popcnt2);*/

    return hadd_impl<T>(x);
}

template <typename T>
std::array<T, native_simd<T>::size> popcount(const native_simd<T>& a) noexcept
{
    alignas(native_simd<T>::alignment) std::array<T, native_simd<T>::size> res;
    popcount_impl(a).store(&res[0]);
    return res;
}

// function andnot: a & ~ b
template <typename T>
native_simd<T> andnot(const native_simd<T>& a, const native_simd<T>& b)
{
    return _mm_andnot_si128(b, a);
}

template <typename T>
static inline native_simd<T> operator!=(const native_simd<T>& a, const native_simd<T>& b) noexcept
{
    return ~(a == b);
}

static inline native_simd<uint8_t> operator<<(const native_simd<uint8_t>& a, int b) noexcept
{
    char mask = static_cast<char>(0xFF >> b);
    __m128i am = _mm_and_si128(a, _mm_set1_epi8(mask));
    return _mm_slli_epi16(am, b);
}

static inline native_simd<uint16_t> operator<<(const native_simd<uint16_t>& a, int b) noexcept
{
    return _mm_slli_epi16(a, b);
}

static inline native_simd<uint32_t> operator<<(const native_simd<uint32_t>& a, int b) noexcept
{
    return _mm_slli_epi32(a, b);
}

static inline native_simd<uint64_t> operator<<(const native_simd<uint64_t>& a, int b) noexcept
{
    return _mm_slli_epi64(a, b);
}

static inline native_simd<uint8_t> operator>>(const native_simd<uint8_t>& a, int b) noexcept
{
    char mask = static_cast<char>(0xFF << b);
    __m128i am = _mm_and_si128(a, _mm_set1_epi8(mask));
    return _mm_srli_epi16(am, b);
}

static inline native_simd<uint16_t> operator>>(const native_simd<uint16_t>& a, int b) noexcept
{
    return _mm_srli_epi16(a, b);
}

static inline native_simd<uint32_t> operator>>(const native_simd<uint32_t>& a, int b) noexcept
{
    return _mm_srli_epi32(a, b);
}

static inline native_simd<uint64_t> operator>>(const native_simd<uint64_t>& a, int b) noexcept
{
    return _mm_srli_epi64(a, b);
}

template <typename T>
native_simd<T> operator&(const native_simd<T>& a, const native_simd<T>& b) noexcept
{
    return _mm_and_si128(a, b);
}

template <typename T>
native_simd<T> operator&=(native_simd<T>& a, const native_simd<T>& b) noexcept
{
    a = a & b;
    return a;
}

template <typename T>
native_simd<T> operator|(const native_simd<T>& a, const native_simd<T>& b) noexcept
{
    return _mm_or_si128(a, b);
}

template <typename T>
native_simd<T> operator|=(native_simd<T>& a, const native_simd<T>& b) noexcept
{
    a = a | b;
    return a;
}

template <typename T>
native_simd<T> operator^(const native_simd<T>& a, const native_simd<T>& b) noexcept
{
    return _mm_xor_si128(a, b);
}

template <typename T>
native_simd<T> operator^=(native_simd<T>& a, const native_simd<T>& b) noexcept
{
    a = a ^ b;
    return a;
}

template <typename T>
native_simd<T> operator~(const native_simd<T>& a) noexcept
{
    return _mm_xor_si128(a, _mm_set1_epi32(-1));
}

template <typename T>
static inline native_simd<T> operator<=(const native_simd<T>& a, const native_simd<T>& b) noexcept
{
    return b >= a;
}

template <typename T>
static inline native_simd<T> operator<(const native_simd<T>& a, const native_simd<T>& b) noexcept
{
    return b > a;
}

/* Result of comparing two native_simd<uint8_t> as bitmask */
class lane_bits {
public:
    explicit lane_bits(const native_simd<uint8_t>& a) noexcept
    {
        bits = static_cast<uint16_t>(_mm_movemask_epi8(a));
    }

    lane_bits operator~() const noexcept
    {
        return lane_bits(static_cast<uint16_t>(~bits));
    }

    bool any() const noexcept
    {
        return bits != 0;
    }

    /* index of the first set lane, the mask must not be empty */
    size_t first_set() const noexcept
    {
        return countr_zero(bits);
    }

    /* index of the last set lane, the mask must not be empty */
    size_t last_set() const noexcept
    {
        return 31 - countl_zero(static_cast<uint32_t>(bits));
    }

private:
    explicit lane_bits(uint16_t b) noexcept : bits(b)
    {}

    uint16_t bits;
};

} // namespace simd_sse2
} // namespace detail
} // namespace rapidfuzz

/* NEON is part of the AArch64 base architecture. The vector code reinterprets
 * 64 bit words as smaller lanes, so it is only enabled for little endian.
 * MSVC defines _M_ARM64 instead; Windows on Arm is always little endian */
#    elif (defined(__aarch64__) && defined(__ARM_NEON) && !defined(__AARCH64EB__)) || defined(_M_ARM64)
#        define RAPIDFUZZ_SIMD
#        define RAPIDFUZZ_NEON
#        define RAPIDFUZZ_LTO_HACK 2

#        include <arm_neon.h>
#        include <array>
#        include <bitset>
#        include <limits>
#        include <ostream>
#        include <stdint.h>

/* 128 bit NEON implementation for AArch64 (little endian).
 *
 * The interface mirrors simd_sse2.hpp. Every native_simd<T> stores its data as a
 * uint8x16_t, so each class only converts to and from a single register type
 * (like __m128i in the SSE2 version). Element-wise operations reinterpret the
 * register to the lane type they need, which compiles to no instructions. */

namespace rapidfuzz {
namespace detail {
namespace simd_neon {

template <typename T>
class native_simd;

template <>
class native_simd<uint64_t> {
public:
    static constexpr int alignment = 16;
    static const int size = 2;
    uint8x16_t vec;

    native_simd() noexcept
    {}

    native_simd(uint8x16_t val) noexcept : vec(val)
    {}

    native_simd(uint64_t a) noexcept
    {
        vec = vreinterpretq_u8_u64(vdupq_n_u64(a));
    }

    native_simd(const void* p) noexcept
    {
        load(p);
    }

    operator uint8x16_t() const noexcept
    {
        return vec;
    }

    native_simd load(const void* p) noexcept
    {
        /* p can point to an array of any integer type. Reading it as bytes is always allowed */
        vec = vld1q_u8(static_cast<const uint8_t*>(p));
        return *this;
    }

    void store(uint64_t* p) const noexcept
    {
        vst1q_u64(p, vreinterpretq_u64_u8(vec));
    }

    /* unaligned store */
    void storeu(uint64_t* p) const noexcept
    {
        vst1q_u64(p, vreinterpretq_u64_u8(vec));
    }

    /* minimum of all lanes */
    uint64_t hmin() const noexcept
    {
        const uint64x2_t v = vreinterpretq_u64_u8(vec);
        const uint64_t lo = vgetq_lane_u64(v, 0);
        const uint64_t hi = vgetq_lane_u64(v, 1);
        return hi < lo ? hi : lo;
    }

    native_simd operator+(const native_simd b) const noexcept
    {
        return vreinterpretq_u8_u64(vaddq_u64(vreinterpretq_u64_u8(vec), vreinterpretq_u64_u8(b.vec)));
    }

    native_simd& operator+=(const native_simd b) noexcept
    {
        *this = *this + b;
        return *this;
    }

    native_simd operator-(const native_simd b) const noexcept
    {
        return vreinterpretq_u8_u64(vsubq_u64(vreinterpretq_u64_u8(vec), vreinterpretq_u64_u8(b.vec)));
    }

    native_simd operator-() const noexcept
    {
        return vreinterpretq_u8_u64(vsubq_u64(vdupq_n_u64(0), vreinterpretq_u64_u8(vec)));
    }

    native_simd& operator-=(const native_simd b) noexcept
    {
        *this = *this - b;
        return *this;
    }

    native_simd operator==(const native_simd& b) const noexcept
    {
        return vreinterpretq_u8_u64(vceqq_u64(vreinterpretq_u64_u8(vec), vreinterpretq_u64_u8(b.vec)));
    }

    native_simd operator>=(const native_simd& b) const noexcept
    {
        return vreinterpretq_u8_u64(vcgeq_u64(vreinterpretq_u64_u8(vec), vreinterpretq_u64_u8(b.vec)));
    }

    native_simd operator>(const native_simd& b) const noexcept
    {
        return vreinterpretq_u8_u64(vcgtq_u64(vreinterpretq_u64_u8(vec), vreinterpretq_u64_u8(b.vec)));
    }
};

template <>
class native_simd<uint32_t> {
public:
    static constexpr int alignment = 16;
    static const int size = 4;
    uint8x16_t vec;

    native_simd() noexcept
    {}

    native_simd(uint8x16_t val) noexcept : vec(val)
    {}

    native_simd(uint32_t a) noexcept
    {
        vec = vreinterpretq_u8_u32(vdupq_n_u32(a));
    }

    native_simd(const void* p) noexcept
    {
        load(p);
    }

    operator uint8x16_t() const noexcept
    {
        return vec;
    }

    native_simd load(const void* p) noexcept
    {
        /* p can point to an array of any integer type. Reading it as bytes is always allowed */
        vec = vld1q_u8(static_cast<const uint8_t*>(p));
        return *this;
    }

    void store(uint32_t* p) const noexcept
    {
        vst1q_u32(p, vreinterpretq_u32_u8(vec));
    }

    /* unaligned store */
    void storeu(uint32_t* p) const noexcept
    {
        vst1q_u32(p, vreinterpretq_u32_u8(vec));
    }

    /* minimum of all lanes */
    uint32_t hmin() const noexcept
    {
        return vminvq_u32(vreinterpretq_u32_u8(vec));
    }

    native_simd max(const native_simd& b) const noexcept
    {
        return vreinterpretq_u8_u32(vmaxq_u32(vreinterpretq_u32_u8(vec), vreinterpretq_u32_u8(b.vec)));
    }

    /* Moves every lane down by one position: result[i] = a[i + 1], and the last lane is the first lane of
     * carry. Chaining it through several vectors shifts a longer array by one element. */
    native_simd shift_down(const native_simd& carry) const noexcept
    {
        return vreinterpretq_u8_u32(vextq_u32(vreinterpretq_u32_u8(vec), vreinterpretq_u32_u8(carry.vec), 1));
    }

    native_simd operator+(const native_simd b) const noexcept
    {
        return vreinterpretq_u8_u32(vaddq_u32(vreinterpretq_u32_u8(vec), vreinterpretq_u32_u8(b.vec)));
    }

    native_simd& operator+=(const native_simd b) noexcept
    {
        *this = *this + b;
        return *this;
    }

    native_simd operator-(const native_simd b) const noexcept
    {
        return vreinterpretq_u8_u32(vsubq_u32(vreinterpretq_u32_u8(vec), vreinterpretq_u32_u8(b.vec)));
    }

    native_simd operator-() const noexcept
    {
        return vreinterpretq_u8_u32(vsubq_u32(vdupq_n_u32(0), vreinterpretq_u32_u8(vec)));
    }

    native_simd& operator-=(const native_simd b) noexcept
    {
        *this = *this - b;
        return *this;
    }

    native_simd operator==(const native_simd& b) const noexcept
    {
        return vreinterpretq_u8_u32(vceqq_u32(vreinterpretq_u32_u8(vec), vreinterpretq_u32_u8(b.vec)));
    }

    native_simd operator>=(const native_simd& b) const noexcept
    {
        return vreinterpretq_u8_u32(vcgeq_u32(vreinterpretq_u32_u8(vec), vreinterpretq_u32_u8(b.vec)));
    }

    native_simd operator>(const native_simd& b) const noexcept
    {
        return vreinterpretq_u8_u32(vcgtq_u32(vreinterpretq_u32_u8(vec), vreinterpretq_u32_u8(b.vec)));
    }
};

template <>
class native_simd<uint16_t> {
public:
    static constexpr int alignment = 16;
    static const int size = 8;
    uint8x16_t vec;

    native_simd() noexcept
    {}

    native_simd(uint8x16_t val) noexcept : vec(val)
    {}

    native_simd(uint16_t a) noexcept
    {
        vec = vreinterpretq_u8_u16(vdupq_n_u16(a));
    }

    native_simd(const void* p) noexcept
    {
        load(p);
    }

    operator uint8x16_t() const noexcept
    {
        return vec;
    }

    native_simd load(const void* p) noexcept
    {
        /* p can point to an array of any integer type. Reading it as bytes is always allowed */
        vec = vld1q_u8(static_cast<const uint8_t*>(p));
        return *this;
    }

    void store(uint16_t* p) const noexcept
    {
        vst1q_u16(p, vreinterpretq_u16_u8(vec));
    }

    /* unaligned store */
    void storeu(uint16_t* p) const noexcept
    {
        vst1q_u16(p, vreinterpretq_u16_u8(vec));
    }

    /* minimum of all lanes */
    uint16_t hmin() const noexcept
    {
        return vminvq_u16(vreinterpretq_u16_u8(vec));
    }

    native_simd max(const native_simd& b) const noexcept
    {
        return vreinterpretq_u8_u16(vmaxq_u16(vreinterpretq_u16_u8(vec), vreinterpretq_u16_u8(b.vec)));
    }

    /* Moves every lane down by one position: result[i] = a[i + 1], and the last lane is the first lane of
     * carry. Chaining it through several vectors shifts a longer array by one element. */
    native_simd shift_down(const native_simd& carry) const noexcept
    {
        return vreinterpretq_u8_u16(vextq_u16(vreinterpretq_u16_u8(vec), vreinterpretq_u16_u8(carry.vec), 1));
    }

    native_simd operator+(const native_simd b) const noexcept
    {
        return vreinterpretq_u8_u16(vaddq_u16(vreinterpretq_u16_u8(vec), vreinterpretq_u16_u8(b.vec)));
    }

    native_simd& operator+=(const native_simd b) noexcept
    {
        *this = *this + b;
        return *this;
    }

    native_simd operator-(const native_simd b) const noexcept
    {
        return vreinterpretq_u8_u16(vsubq_u16(vreinterpretq_u16_u8(vec), vreinterpretq_u16_u8(b.vec)));
    }

    native_simd operator-() const noexcept
    {
        return vreinterpretq_u8_u16(vsubq_u16(vdupq_n_u16(0), vreinterpretq_u16_u8(vec)));
    }

    native_simd& operator-=(const native_simd b) noexcept
    {
        *this = *this - b;
        return *this;
    }

    native_simd operator==(const native_simd& b) const noexcept
    {
        return vreinterpretq_u8_u16(vceqq_u16(vreinterpretq_u16_u8(vec), vreinterpretq_u16_u8(b.vec)));
    }

    native_simd operator>=(const native_simd& b) const noexcept
    {
        return vreinterpretq_u8_u16(vcgeq_u16(vreinterpretq_u16_u8(vec), vreinterpretq_u16_u8(b.vec)));
    }

    native_simd operator>(const native_simd& b) const noexcept
    {
        return vreinterpretq_u8_u16(vcgtq_u16(vreinterpretq_u16_u8(vec), vreinterpretq_u16_u8(b.vec)));
    }
};

template <>
class native_simd<uint8_t> {
public:
    static constexpr int alignment = 16;
    static const int size = 16;
    uint8x16_t vec;

    native_simd() noexcept
    {}

    native_simd(uint8x16_t val) noexcept : vec(val)
    {}

    native_simd(uint8_t a) noexcept
    {
        vec = vdupq_n_u8(a);
    }

    native_simd(const void* p) noexcept
    {
        load(p);
    }

    operator uint8x16_t() const noexcept
    {
        return vec;
    }

    native_simd load(const void* p) noexcept
    {
        /* p can point to an array of any integer type. Reading it as bytes is always allowed */
        vec = vld1q_u8(static_cast<const uint8_t*>(p));
        return *this;
    }

    void store(uint8_t* p) const noexcept
    {
        vst1q_u8(p, vec);
    }

    /* unaligned store */
    void storeu(uint8_t* p) const noexcept
    {
        vst1q_u8(p, vec);
    }

    /* minimum of all lanes */
    uint8_t hmin() const noexcept
    {
        return vminvq_u8(vec);
    }

    native_simd operator+(const native_simd b) const noexcept
    {
        return vaddq_u8(vec, b.vec);
    }

    native_simd& operator+=(const native_simd b) noexcept
    {
        *this = *this + b;
        return *this;
    }

    native_simd operator-(const native_simd b) const noexcept
    {
        return vsubq_u8(vec, b.vec);
    }

    native_simd operator-() const noexcept
    {
        return vsubq_u8(vdupq_n_u8(0), vec);
    }

    native_simd& operator-=(const native_simd b) noexcept
    {
        *this = *this - b;
        return *this;
    }

    native_simd operator==(const native_simd& b) const noexcept
    {
        return vceqq_u8(vec, b.vec);
    }

    native_simd operator>=(const native_simd& b) const noexcept
    {
        return vcgeq_u8(vec, b.vec);
    }

    native_simd operator>(const native_simd& b) const noexcept
    {
        return vcgtq_u8(vec, b.vec);
    }
};

template <typename T>
std::ostream& operator<<(std::ostream& os, const native_simd<T>& a)
{
    alignas(native_simd<T>::alignment) std::array<T, native_simd<T>::size> res;
    a.store(&res[0]);

    for (size_t i = res.size() - 1; i != 0; i--)
        os << std::bitset<std::numeric_limits<T>::digits>(res[i]) << "|";

    os << std::bitset<std::numeric_limits<T>::digits>(res[0]);
    return os;
}

/* vcntq_u8 counts the bits of every byte. The byte counts are then widened to the lane
 * size by pairwise adding neighbouring lanes (vpaddlq), which can not overflow */
template <typename T>
uint8x16_t hadd_impl(uint8x16_t x) noexcept;

template <>
inline uint8x16_t hadd_impl<uint8_t>(uint8x16_t x) noexcept
{
    return x;
}

template <>
inline uint8x16_t hadd_impl<uint16_t>(uint8x16_t x) noexcept
{
    return vreinterpretq_u8_u16(vpaddlq_u8(x));
}

template <>
inline uint8x16_t hadd_impl<uint32_t>(uint8x16_t x) noexcept
{
    return vreinterpretq_u8_u32(vpaddlq_u16(vpaddlq_u8(x)));
}

template <>
inline uint8x16_t hadd_impl<uint64_t>(uint8x16_t x) noexcept
{
    return vreinterpretq_u8_u64(vpaddlq_u32(vpaddlq_u16(vpaddlq_u8(x))));
}

template <typename T>
native_simd<T> popcount_impl(const native_simd<T>& v) noexcept
{
    return hadd_impl<T>(vcntq_u8(v));
}

template <typename T>
std::array<T, native_simd<T>::size> popcount(const native_simd<T>& a) noexcept
{
    alignas(native_simd<T>::alignment) std::array<T, native_simd<T>::size> res;
    popcount_impl(a).store(&res[0]);
    return res;
}

// function andnot: a & ~ b
template <typename T>
native_simd<T> andnot(const native_simd<T>& a, const native_simd<T>& b)
{
    return vbicq_u8(a, b);
}

template <typename T>
static inline native_simd<T> operator!=(const native_simd<T>& a, const native_simd<T>& b) noexcept
{
    return ~(a == b);
}

/* vshlq_* shifts by a signed per lane count held in a register, so the shift width does
 * not have to be a compile time constant. A negative count shifts to the right. Counts
 * of the lane width or more give 0, just like the SSE2 shifts */
static inline native_simd<uint8_t> operator<<(const native_simd<uint8_t>& a, int b) noexcept
{
    return vshlq_u8(a, vdupq_n_s8(static_cast<int8_t>(b)));
}

static inline native_simd<uint16_t> operator<<(const native_simd<uint16_t>& a, int b) noexcept
{
    return vreinterpretq_u8_u16(vshlq_u16(vreinterpretq_u16_u8(a), vdupq_n_s16(static_cast<int16_t>(b))));
}

static inline native_simd<uint32_t> operator<<(const native_simd<uint32_t>& a, int b) noexcept
{
    return vreinterpretq_u8_u32(vshlq_u32(vreinterpretq_u32_u8(a), vdupq_n_s32(b)));
}

static inline native_simd<uint64_t> operator<<(const native_simd<uint64_t>& a, int b) noexcept
{
    return vreinterpretq_u8_u64(vshlq_u64(vreinterpretq_u64_u8(a), vdupq_n_s64(b)));
}

static inline native_simd<uint8_t> operator>>(const native_simd<uint8_t>& a, int b) noexcept
{
    return vshlq_u8(a, vdupq_n_s8(static_cast<int8_t>(-b)));
}

static inline native_simd<uint16_t> operator>>(const native_simd<uint16_t>& a, int b) noexcept
{
    return vreinterpretq_u8_u16(vshlq_u16(vreinterpretq_u16_u8(a), vdupq_n_s16(static_cast<int16_t>(-b))));
}

static inline native_simd<uint32_t> operator>>(const native_simd<uint32_t>& a, int b) noexcept
{
    return vreinterpretq_u8_u32(vshlq_u32(vreinterpretq_u32_u8(a), vdupq_n_s32(-b)));
}

static inline native_simd<uint64_t> operator>>(const native_simd<uint64_t>& a, int b) noexcept
{
    return vreinterpretq_u8_u64(vshlq_u64(vreinterpretq_u64_u8(a), vdupq_n_s64(-b)));
}

template <typename T>
native_simd<T> operator&(const native_simd<T>& a, const native_simd<T>& b) noexcept
{
    return vandq_u8(a, b);
}

template <typename T>
native_simd<T> operator&=(native_simd<T>& a, const native_simd<T>& b) noexcept
{
    a = a & b;
    return a;
}

template <typename T>
native_simd<T> operator|(const native_simd<T>& a, const native_simd<T>& b) noexcept
{
    return vorrq_u8(a, b);
}

template <typename T>
native_simd<T> operator|=(native_simd<T>& a, const native_simd<T>& b) noexcept
{
    a = a | b;
    return a;
}

template <typename T>
native_simd<T> operator^(const native_simd<T>& a, const native_simd<T>& b) noexcept
{
    return veorq_u8(a, b);
}

template <typename T>
native_simd<T> operator^=(native_simd<T>& a, const native_simd<T>& b) noexcept
{
    a = a ^ b;
    return a;
}

template <typename T>
native_simd<T> operator~(const native_simd<T>& a) noexcept
{
    return vmvnq_u8(a);
}

template <typename T>
static inline native_simd<T> operator<=(const native_simd<T>& a, const native_simd<T>& b) noexcept
{
    return b >= a;
}

template <typename T>
static inline native_simd<T> operator<(const native_simd<T>& a, const native_simd<T>& b) noexcept
{
    return b > a;
}

/* The maximum of every byte. Like the AVX2 version it is only used on values below 256, where it gives the
 * maximum of every lane */
template <typename T>
static inline native_simd<T> max8(const native_simd<T>& a, const native_simd<T>& b) noexcept
{
    return vmaxq_u8(a, b);
}

/* Shift every lane left by the count in the same lane. NEON does this natively for every lane size, so
 * unlike AVX2 no emulation is needed for 8 and 16 bit lanes. The shift uses the lowest byte of each count,
 * so counts must be below 128; counts of the lane width or more give 0 */
static inline native_simd<uint8_t> sllv(const native_simd<uint8_t>& a,
                                        const native_simd<uint8_t>& count) noexcept
{
    return vshlq_u8(a, vreinterpretq_s8_u8(count));
}

static inline native_simd<uint16_t> sllv(const native_simd<uint16_t>& a,
                                         const native_simd<uint16_t>& count) noexcept
{
    return vreinterpretq_u8_u16(vshlq_u16(vreinterpretq_u16_u8(a), vreinterpretq_s16_u8(count)));
}

static inline native_simd<uint32_t> sllv(const native_simd<uint32_t>& a,
                                         const native_simd<uint32_t>& count) noexcept
{
    return vreinterpretq_u8_u32(vshlq_u32(vreinterpretq_u32_u8(a), vreinterpretq_s32_u8(count)));
}

static inline native_simd<uint64_t> sllv(const native_simd<uint64_t>& a,
                                         const native_simd<uint64_t>& count) noexcept
{
    return vreinterpretq_u8_u64(vshlq_u64(vreinterpretq_u64_u8(a), vreinterpretq_s64_u8(count)));
}

/* Result of comparing two native_simd<uint8_t> as bitmask */
class lane_bits {
public:
    explicit lane_bits(const native_simd<uint8_t>& a) noexcept
    {
        /* narrowing shift keeps a nibble per lane of a comparison result */
        bits = vget_lane_u64(vreinterpret_u64_u8(vshrn_n_u16(vreinterpretq_u16_u8(a.vec), 4)), 0);
    }

    lane_bits operator~() const noexcept
    {
        return lane_bits(~bits);
    }

    bool any() const noexcept
    {
        return bits != 0;
    }

    /* index of the first set lane, the mask must not be empty */
    size_t first_set() const noexcept
    {
        return countr_zero(bits) >> 2;
    }

    /* index of the last set lane, the mask must not be empty */
    size_t last_set() const noexcept
    {
        return (63 - countl_zero(bits)) >> 2;
    }

private:
    explicit lane_bits(uint64_t b) noexcept : bits(b)
    {}

    uint64_t bits;
};

} // namespace simd_neon
} // namespace detail
} // namespace rapidfuzz

#    endif
#endif

#include <algorithm>
#include <stdexcept>
#include <vector>

#ifdef RAPIDFUZZ_SIMD

namespace rapidfuzz {
namespace detail {

/**
 * @brief bitvectors of strings with at most MaxLen (<= 64) characters, which are processed in groups of
 * native_simd<VecType>::size strings (VecType is selected based on MaxLen).
 *
 * The strings are packed back to back into the 64 bit words of a BlockPatternMatchVector, so one simd load
 * fetches the bitvectors of one string for every lane.
 */
template <int MaxLen>
struct MultiShortPatternStorage {
    static_assert(MaxLen <= 64, "expected MaxLen <= 64");

    RAPIDFUZZ_CONSTEXPR_CXX14 static size_t get_vec_size()
    {
#    ifdef RAPIDFUZZ_AVX2
        using namespace simd_avx2;
#    elif defined(RAPIDFUZZ_NEON)
        using namespace simd_neon;
#    else
        using namespace simd_sse2;
#    endif
        RAPIDFUZZ_IF_CONSTEXPR (MaxLen <= 8)
            return native_simd<uint8_t>::size;
        else RAPIDFUZZ_IF_CONSTEXPR (MaxLen <= 16)
            return native_simd<uint16_t>::size;
        else RAPIDFUZZ_IF_CONSTEXPR (MaxLen <= 32)
            return native_simd<uint32_t>::size;
        else
            return native_simd<uint64_t>::size;
    }

    static size_t find_block_count(size_t count)
    {
        size_t vec_size = get_vec_size();
        size_t simd_vec_count = ceil_div(count, vec_size);
        return ceil_div(simd_vec_count * vec_size * MaxLen, 64);
    }

    explicit MultiShortPatternStorage(size_t count)
        : input_count(count), pos(0), PM(find_block_count(count) * 64)
    {}

    /* number of results, which are written (multiple of the vector size) */
    size_t result_count() const
    {
        size_t vec_size = get_vec_size();
        return ceil_div(input_count, vec_size) * vec_size;
    }

    template <typename InputIt1>
    size_t insert(InputIt1 first1, InputIt1 last1)
    {
        int block_pos = static_cast<int>((pos * MaxLen) % 64);
        auto block = (pos * MaxLen) / 64;
        assert(std::distance(first1, last1) <= MaxLen);

        if (pos >= input_count) throw std::invalid_argument("out of bounds insert");

        for (; first1 != last1; ++first1) {
            PM.insert(block, *first1, block_pos);
            block_pos++;
        }
        return pos++;
    }

    size_t input_count;
    size_t pos;
    BlockPatternMatchVector PM;
};

/**
 * @brief bitvectors of arbitrary long strings, which are processed in groups of native_simd<uint64_t>::size
 * strings (4 with AVX2, 2 with SSE2) using the blockwise algorithm.
 *
 * The bitvectors of a group are interleaved: for every character the 64 bit words of all strings of the
 * group are stored next to each other for each block of 64 characters. So one simd load fetches the
 * bitvectors of one block of all strings in the group. This is fastest when the strings are of similar
 * length, since every group needs as many blocks as its longest string.
 */
struct MultiLongPatternStorage {
    static constexpr size_t get_lanes()
    {
#    ifdef RAPIDFUZZ_AVX2
        return simd_avx2::native_simd<uint64_t>::size;
#    elif defined(RAPIDFUZZ_NEON)
        return simd_neon::native_simd<uint64_t>::size;
#    else
        return simd_sse2::native_simd<uint64_t>::size;
#    endif
    }

    /**
     * @param count number of strings, that are going to be inserted
     * @param longest_len length of the longest string, that is going to be inserted
     */
    MultiLongPatternStorage(size_t count, size_t longest_len)
        : input_count(count),
          pos(0),
          block_stride(std::max<size_t>(1, ceil_div(longest_len, 64))),
          PM(ceil_div(count, get_lanes()) * block_stride * get_lanes() * 64),
          group_blocks(ceil_div(count, get_lanes()), 0)
    {
        str_lens.resize(result_count());
    }

    /* number of results, which are written (multiple of the lanes) */
    size_t result_count() const
    {
        return ceil_div(input_count, get_lanes()) * get_lanes();
    }

    template <typename InputIt1>
    void insert(InputIt1 first1, InputIt1 last1)
    {
        size_t len = static_cast<size_t>(std::distance(first1, last1));
        if (pos >= input_count) throw std::invalid_argument("out of bounds insert");
        if (len > block_stride * 64) throw std::invalid_argument("string longer than max_len");

        size_t group = pos / get_lanes();
        size_t lane = pos % get_lanes();
        str_lens[pos] = len;
        group_blocks[group] = std::max(group_blocks[group], ceil_div(len, 64));

        size_t i = 0;
        for (; first1 != last1; ++first1, ++i) {
            size_t word = (group * block_stride + i / 64) * get_lanes() + lane;
            PM.insert(word, *first1, static_cast<int>(i % 64));
        }
        pos++;
    }

    /**
     * @brief calls kernel(group_scores, PM, word_offset, words, lens1) for every group of strings. The
     * 64 bit word of block b and lane j of a group is word `word_offset + b * lanes + j` of PM.
     */
    template <typename Kernel>
    void for_each_group(size_t* scores, size_t score_count, Kernel kernel) const
    {
        if (score_count < result_count())
            throw std::invalid_argument("scores has to have >= result_count() elements");

        constexpr size_t lanes = get_lanes();
        for (size_t group = 0; group < group_blocks.size(); ++group)
            kernel(scores + group * lanes, PM, group * block_stride * lanes, group_blocks[group],
                   &str_lens[group * lanes]);
    }

    size_t input_count;
    size_t pos;
    /* blocks per group in PM */
    size_t block_stride;
    BlockPatternMatchVector PM;
    /* blocks used by the longest string of each group */
    std::vector<size_t> group_blocks;
    std::vector<size_t> str_lens;
};

} // namespace detail
} // namespace rapidfuzz

#endif /* RAPIDFUZZ_SIMD */

#include <algorithm>
#include <stddef.h>
#include <stdexcept>
#include <stdint.h>
#include <vector>

namespace rapidfuzz {

/** @defgroup EditOperations Edit operations */

/**
 * @brief Edit operation types used by the Levenshtein distance
 * @ingroup EditOperations
 */
enum class EditType {
    None = 0,     /**< No Operation required */
    Replace = 1,  /**< Replace a character if a string by another character */
    Insert = 2,   /**< Insert a character into a string */
    Delete = 3,   /**< Delete a character from a string */
    Transpose = 4 /**< Exchange two characters of a string */
};

/**
 * @brief A single edit operation of type `type`, which is applied to the source string
 * @ingroup EditOperations
 *
 * - `Replace`: replace the character at `src_pos` with the character at `dest_pos`
 * - `Insert`: insert the character from `dest_pos` at `src_pos`
 * - `Delete`: delete the character at `src_pos`
 * - `Transpose`: exchange the characters at `src_pos` and `src_pos2`, which end up at `dest_pos2` and
 *   `dest_pos`. Characters between them are handled by their own operations
 */
struct EditOp {
    EditType type;    /**< type of the edit operation */
    size_t src_pos;   /**< index into the source string */
    size_t dest_pos;  /**< index into the destination string */
    size_t src_pos2;  /**< second index into the source string (only Transpose) */
    size_t dest_pos2; /**< second index into the destination string (only Transpose) */

    EditOp() : type(EditType::None), src_pos(0), dest_pos(0), src_pos2(0), dest_pos2(0)
    {}

    EditOp(EditType type_, size_t src_pos_, size_t dest_pos_)
        : type(type_), src_pos(src_pos_), dest_pos(dest_pos_), src_pos2(0), dest_pos2(0)
    {}

    EditOp(EditType type_, size_t src_pos_, size_t dest_pos_, size_t src_pos2_, size_t dest_pos2_)
        : type(type_), src_pos(src_pos_), dest_pos(dest_pos_), src_pos2(src_pos2_), dest_pos2(dest_pos2_)
    {}
};

inline bool operator==(EditOp a, EditOp b)
{
    if (a.type != b.type || a.src_pos != b.src_pos || a.dest_pos != b.dest_pos) return false;

    return a.type != EditType::Transpose || (a.src_pos2 == b.src_pos2 && a.dest_pos2 == b.dest_pos2);
}

inline bool operator!=(EditOp a, EditOp b)
{
    return !(a == b);
}

/**
 * @brief A single edit operation of type `type`, which is applied to ranges of the source string
 * @ingroup EditOperations
 *
 * - `None`: `s1[src_begin:src_end] == s2[dest_begin:dest_end]`
 * - `Replace`: `s1[src_begin:src_end]` should be replaced by `s2[dest_begin:dest_end]`
 * - `Insert`: `s2[dest_begin:dest_end]` should be inserted at `s1[src_begin:src_begin]`. Note that
 *   `src_begin == src_end` in this case.
 * - `Delete`: `s1[src_begin:src_end]` should be deleted. Note that `dest_begin == dest_end` in this case.
 * - `Transpose`: the first and last character of `s1[src_begin:src_end]` exchange their places, so it
 *   becomes `s2[dest_begin:dest_end]`. Characters in between are deleted (`"axb" -> "ba"`) or inserted
 *   (`"ab" -> "bxa"`), so at most one of the two ranges is longer than 2.
 */
struct Opcode {
    EditType type;     /**< type of the edit operation */
    size_t src_begin;  /**< index into the source string */
    size_t src_end;    /**< index into the source string */
    size_t dest_begin; /**< index into the destination string */
    size_t dest_end;   /**< index into the destination string */

    Opcode() : type(EditType::None), src_begin(0), src_end(0), dest_begin(0), dest_end(0)
    {}

    Opcode(EditType type_, size_t src_begin_, size_t src_end_, size_t dest_begin_, size_t dest_end_)
        : type(type_), src_begin(src_begin_), src_end(src_end_), dest_begin(dest_begin_), dest_end(dest_end_)
    {}
};

inline bool operator==(Opcode a, Opcode b)
{
    return (a.type == b.type) && (a.src_begin == b.src_begin) && (a.src_end == b.src_end) &&
           (a.dest_begin == b.dest_begin) && (a.dest_end == b.dest_end);
}

inline bool operator!=(Opcode a, Opcode b)
{
    return !(a == b);
}

namespace detail {
template <typename Vec>
auto vector_slice(const Vec& vec, int start, int stop, int step) -> Vec
{
    Vec new_vec;

    if (step == 0) throw std::invalid_argument("slice step cannot be zero");
    if (step < 0) throw std::invalid_argument("step sizes below 0 lead to an invalid order of editops");

    if (start < 0)
        start = std::max<int>(start + static_cast<int>(vec.size()), 0);
    else if (start > static_cast<int>(vec.size()))
        start = static_cast<int>(vec.size());

    if (stop < 0)
        stop = std::max<int>(stop + static_cast<int>(vec.size()), 0);
    else if (stop > static_cast<int>(vec.size()))
        stop = static_cast<int>(vec.size());

    if (start >= stop) return new_vec;

    int count = (stop - 1 - start) / step + 1;
    new_vec.reserve(static_cast<size_t>(count));

    for (int i = start; i < stop; i += step)
        new_vec.push_back(vec[static_cast<size_t>(i)]);

    return new_vec;
}

template <typename Vec>
void vector_remove_slice(Vec& vec, int start, int stop, int step)
{
    if (step == 0) throw std::invalid_argument("slice step cannot be zero");
    if (step < 0) throw std::invalid_argument("step sizes below 0 lead to an invalid order of editops");

    if (start < 0)
        start = std::max<int>(start + static_cast<int>(vec.size()), 0);
    else if (start > static_cast<int>(vec.size()))
        start = static_cast<int>(vec.size());

    if (stop < 0)
        stop = std::max<int>(stop + static_cast<int>(vec.size()), 0);
    else if (stop > static_cast<int>(vec.size()))
        stop = static_cast<int>(vec.size());

    if (start >= stop) return;

    auto iter = vec.begin() + start;
    for (int i = start; i < static_cast<int>(vec.size()); i++)
        if (i >= stop || ((i - start) % step != 0)) *(iter++) = vec[static_cast<size_t>(i)];

    vec.resize(static_cast<size_t>(std::distance(vec.begin(), iter)));
    vec.shrink_to_fit();
}

} // namespace detail

class Opcodes;

/**
 * @brief List of EditOp that describes how to turn a source string into a destination string
 * @ingroup EditOperations
 *
 * It behaves like a `std::vector<EditOp>` (element access, iterators, capacity and modifiers) and
 * additionally stores the lengths of the source and destination string.
 */
class Editops : private std::vector<EditOp> {
public:
    using std::vector<EditOp>::size_type;

    Editops() noexcept : src_len(0), dest_len(0)
    {}

    Editops(size_type count, const EditOp& value) : std::vector<EditOp>(count, value), src_len(0), dest_len(0)
    {}

    explicit Editops(size_type count) : std::vector<EditOp>(count), src_len(0), dest_len(0)
    {}

    Editops(const Editops& other)
        : std::vector<EditOp>(other), src_len(other.src_len), dest_len(other.dest_len)
    {}

    /** @brief Converts Opcodes into the corresponding edit operations */
    Editops(const Opcodes& other);

    Editops(Editops&& other) noexcept
    {
        swap(other);
    }

    Editops& operator=(Editops other) noexcept
    {
        swap(other);
        return *this;
    }

    /* Element access */
    using std::vector<EditOp>::at;
    using std::vector<EditOp>::operator[];
    using std::vector<EditOp>::front;
    using std::vector<EditOp>::back;
    using std::vector<EditOp>::data;

    /* Iterators */
    using std::vector<EditOp>::begin;
    using std::vector<EditOp>::cbegin;
    using std::vector<EditOp>::end;
    using std::vector<EditOp>::cend;
    using std::vector<EditOp>::rbegin;
    using std::vector<EditOp>::crbegin;
    using std::vector<EditOp>::rend;
    using std::vector<EditOp>::crend;

    /* Capacity */
    using std::vector<EditOp>::empty;
    using std::vector<EditOp>::size;
    using std::vector<EditOp>::max_size;
    using std::vector<EditOp>::reserve;
    using std::vector<EditOp>::capacity;
    using std::vector<EditOp>::shrink_to_fit;

    /* Modifiers */
    using std::vector<EditOp>::clear;
    using std::vector<EditOp>::insert;
    using std::vector<EditOp>::emplace;
    using std::vector<EditOp>::erase;
    using std::vector<EditOp>::push_back;
    using std::vector<EditOp>::emplace_back;
    using std::vector<EditOp>::pop_back;
    using std::vector<EditOp>::resize;

    void swap(Editops& rhs) noexcept
    {
        std::swap(src_len, rhs.src_len);
        std::swap(dest_len, rhs.dest_len);
        std::vector<EditOp>::swap(rhs);
    }

    /** @brief Returns the edit operations selected by the slice `[start:stop:step]` (same semantics as in
     * Python) */
    Editops slice(int start, int stop, int step = 1) const
    {
        Editops ed_slice = detail::vector_slice(*this, start, stop, step);
        ed_slice.src_len = src_len;
        ed_slice.dest_len = dest_len;
        return ed_slice;
    }

    /** @brief Removes the edit operations selected by the slice `[start:stop:step]` */
    void remove_slice(int start, int stop, int step = 1)
    {
        detail::vector_remove_slice(*this, start, stop, step);
    }

    /** @brief Returns the edit operations in reversed order */
    Editops reverse() const
    {
        Editops reversed = *this;
        std::reverse(reversed.begin(), reversed.end());
        return reversed;
    }

    /** @brief Returns the length of the source string */
    size_t get_src_len() const noexcept
    {
        return src_len;
    }
    /** @brief Sets the length of the source string */
    void set_src_len(size_t len) noexcept
    {
        src_len = len;
    }
    /** @brief Returns the length of the destination string */
    size_t get_dest_len() const noexcept
    {
        return dest_len;
    }
    /** @brief Sets the length of the destination string */
    void set_dest_len(size_t len) noexcept
    {
        dest_len = len;
    }

    /**
     * @brief Overload taking the sequences as iterator ranges `[first1, last1)` and `[first2, last2)`.
     */
    template <typename ReturnType, typename InputIt1, typename InputIt2>
    ReturnType apply(InputIt1 first1, InputIt1 last1, InputIt2 first2, InputIt2 last2) const;

    /**
     * @brief Applies the edit operations to `s1` and returns the result.
     *
     * Characters that are inserted or replaced are taken from `s2`.
     *
     * @tparam ReturnType container type of the result, e.g. `std::string` or `std::vector<uint8_t>`
     * @param s1 source sequence the edit operations were calculated for
     * @param s2 destination sequence the edit operations were calculated for
     * @return the result of applying the edit operations to `s1`
     */
    template <typename ReturnType, typename Sentence1, typename Sentence2>
    ReturnType apply(const Sentence1& s1, const Sentence2& s2) const;

    /** @brief Returns the edit operations that turn the destination string back into the source string */
    Editops inverse() const
    {
        Editops inv_ops = *this;
        std::swap(inv_ops.src_len, inv_ops.dest_len);
        for (auto& op : inv_ops) {
            std::swap(op.src_pos, op.dest_pos);
            if (op.type == EditType::Transpose)
                std::swap(op.src_pos2, op.dest_pos2);
            else if (op.type == EditType::Delete)
                op.type = EditType::Insert;
            else if (op.type == EditType::Insert)
                op.type = EditType::Delete;
        }
        return inv_ops;
    }

    /**
     * @brief Returns the edit operations that remain after removing `subsequence`
     * @throws std::invalid_argument if `subsequence` is not a subsequence of the edit operations
     */
    Editops remove_subsequence(const Editops& subsequence) const
    {
        Editops result;
        result.set_dest_len(dest_len);

        if (subsequence.size() > size()) throw std::invalid_argument("subsequence is not a subsequence");

        result.resize(size() - subsequence.size());

        /* offset to correct removed edit operations */
        ptrdiff_t offset = 0;
        auto op_iter = begin();
        auto op_end = end();
        size_t result_pos = 0;

        /* A Transpose that is kept has to be corrected for the removed operations up to its second
         * position. The ones before it are part of offset, but the Delete / Insert operations between the
         * transposed characters follow it in the sequence, so they have to be looked up. sub_index is the
         * first operation of the subsequence, which was not removed yet. */
        auto add_kept = [&](const EditOp& op, size_t sub_index) {
            result[result_pos] = op;
            result[result_pos].src_pos =
                static_cast<size_t>(static_cast<ptrdiff_t>(result[result_pos].src_pos) + offset);

            if (op.type == EditType::Transpose) {
                ptrdiff_t offset2 = offset;
                for (size_t k = sub_index; k < subsequence.size() && subsequence[k].src_pos <= op.src_pos2;
                     ++k)
                {
                    if (subsequence[k].type == EditType::Insert)
                        offset2++;
                    else if (subsequence[k].type == EditType::Delete && subsequence[k].src_pos < op.src_pos2)
                        offset2--;
                }
                result[result_pos].src_pos2 =
                    static_cast<size_t>(static_cast<ptrdiff_t>(op.src_pos2) + offset2);
            }
            result_pos++;
        };

        size_t sub_index = 0;
        for (const auto& sop : subsequence) {
            for (; op_iter != op_end && sop != *op_iter; op_iter++) {
                if (result_pos >= result.size())
                    throw std::invalid_argument("subsequence is not a subsequence");

                add_kept(*op_iter, sub_index);
            }
            /* element of subsequence not part of the sequence */
            if (op_iter == op_end) throw std::invalid_argument("subsequence is not a subsequence");

            if (sop.type == EditType::Insert)
                offset++;
            else if (sop.type == EditType::Delete)
                offset--;
            op_iter++;
            sub_index++;
        }

        /* add remaining elements */
        for (; op_iter != op_end; op_iter++)
            add_kept(*op_iter, sub_index);

        /* The remaining operations start from the string after applying the subsequence. */
        result.set_src_len(static_cast<size_t>(static_cast<ptrdiff_t>(src_len) + offset));
        return result;
    }

private:
    size_t src_len;
    size_t dest_len;
};

inline bool operator==(const Editops& lhs, const Editops& rhs)
{
    if (lhs.get_src_len() != rhs.get_src_len() || lhs.get_dest_len() != rhs.get_dest_len()) return false;

    if (lhs.size() != rhs.size()) return false;

    return std::equal(lhs.begin(), lhs.end(), rhs.begin());
}

inline bool operator!=(const Editops& lhs, const Editops& rhs)
{
    return !(lhs == rhs);
}

inline void swap(Editops& lhs, Editops& rhs) noexcept(noexcept(lhs.swap(rhs)))
{
    lhs.swap(rhs);
}

/**
 * @brief List of Opcode that describes how to turn a source string into a destination string
 * @ingroup EditOperations
 *
 * It behaves like a `std::vector<Opcode>`, offers the same `slice`, `reverse` and `inverse` as Editops and
 * stores the lengths of the source and destination string. It can be converted to and from Editops.
 */
class Opcodes : private std::vector<Opcode> {
public:
    using std::vector<Opcode>::size_type;

    Opcodes() noexcept : src_len(0), dest_len(0)
    {}

    Opcodes(size_type count, const Opcode& value) : std::vector<Opcode>(count, value), src_len(0), dest_len(0)
    {}

    explicit Opcodes(size_type count) : std::vector<Opcode>(count), src_len(0), dest_len(0)
    {}

    Opcodes(const Opcodes& other)
        : std::vector<Opcode>(other), src_len(other.src_len), dest_len(other.dest_len)
    {}

    Opcodes(const Editops& other);

    Opcodes(Opcodes&& other) noexcept
    {
        swap(other);
    }

    Opcodes& operator=(Opcodes other) noexcept
    {
        swap(other);
        return *this;
    }

    /* Element access */
    using std::vector<Opcode>::at;
    using std::vector<Opcode>::operator[];
    using std::vector<Opcode>::front;
    using std::vector<Opcode>::back;
    using std::vector<Opcode>::data;

    /* Iterators */
    using std::vector<Opcode>::begin;
    using std::vector<Opcode>::cbegin;
    using std::vector<Opcode>::end;
    using std::vector<Opcode>::cend;
    using std::vector<Opcode>::rbegin;
    using std::vector<Opcode>::crbegin;
    using std::vector<Opcode>::rend;
    using std::vector<Opcode>::crend;

    /* Capacity */
    using std::vector<Opcode>::empty;
    using std::vector<Opcode>::size;
    using std::vector<Opcode>::max_size;
    using std::vector<Opcode>::reserve;
    using std::vector<Opcode>::capacity;
    using std::vector<Opcode>::shrink_to_fit;

    /* Modifiers */
    using std::vector<Opcode>::clear;
    using std::vector<Opcode>::insert;
    using std::vector<Opcode>::emplace;
    using std::vector<Opcode>::erase;
    using std::vector<Opcode>::push_back;
    using std::vector<Opcode>::emplace_back;
    using std::vector<Opcode>::pop_back;
    using std::vector<Opcode>::resize;

    void swap(Opcodes& rhs) noexcept
    {
        std::swap(src_len, rhs.src_len);
        std::swap(dest_len, rhs.dest_len);
        std::vector<Opcode>::swap(rhs);
    }

    /** @brief Returns the opcodes selected by the slice `[start:stop:step]` (same semantics as in Python) */
    Opcodes slice(int start, int stop, int step = 1) const
    {
        Opcodes ed_slice = detail::vector_slice(*this, start, stop, step);
        ed_slice.src_len = src_len;
        ed_slice.dest_len = dest_len;
        return ed_slice;
    }

    /** @brief Returns the opcodes in reversed order */
    Opcodes reverse() const
    {
        Opcodes reversed = *this;
        std::reverse(reversed.begin(), reversed.end());
        return reversed;
    }

    /** @brief Returns the length of the source string */
    size_t get_src_len() const noexcept
    {
        return src_len;
    }
    /** @brief Sets the length of the source string */
    void set_src_len(size_t len) noexcept
    {
        src_len = len;
    }
    /** @brief Returns the length of the destination string */
    size_t get_dest_len() const noexcept
    {
        return dest_len;
    }
    /** @brief Sets the length of the destination string */
    void set_dest_len(size_t len) noexcept
    {
        dest_len = len;
    }

    /**
     * @brief Overload taking the sequences as iterator ranges `[first1, last1)` and `[first2, last2)`.
     */
    template <typename ReturnType, typename InputIt1, typename InputIt2>
    ReturnType apply(InputIt1 first1, InputIt1 last1, InputIt2 first2, InputIt2 last2) const;

    /**
     * @brief Applies the opcodes to `s1` and returns the result.
     *
     * Characters that are inserted or replaced are taken from `s2`.
     *
     * @tparam ReturnType container type of the result, e.g. `std::string` or `std::vector<uint8_t>`
     * @param s1 source sequence the opcodes were calculated for
     * @param s2 destination sequence the opcodes were calculated for
     * @return the result of applying the opcodes to `s1`
     */
    template <typename ReturnType, typename Sentence1, typename Sentence2>
    ReturnType apply(const Sentence1& s1, const Sentence2& s2) const;

    /** @brief Returns the opcodes that turn the destination string back into the source string */
    Opcodes inverse() const
    {
        Opcodes inv_ops = *this;
        std::swap(inv_ops.src_len, inv_ops.dest_len);
        for (auto& op : inv_ops) {
            std::swap(op.src_begin, op.dest_begin);
            std::swap(op.src_end, op.dest_end);
            if (op.type == EditType::Delete)
                op.type = EditType::Insert;
            else if (op.type == EditType::Insert)
                op.type = EditType::Delete;
        }
        return inv_ops;
    }

private:
    size_t src_len;
    size_t dest_len;
};

inline bool operator==(const Opcodes& lhs, const Opcodes& rhs)
{
    if (lhs.get_src_len() != rhs.get_src_len() || lhs.get_dest_len() != rhs.get_dest_len()) return false;

    if (lhs.size() != rhs.size()) return false;

    return std::equal(lhs.begin(), lhs.end(), rhs.begin());
}

inline bool operator!=(const Opcodes& lhs, const Opcodes& rhs)
{
    return !(lhs == rhs);
}

inline void swap(Opcodes& lhs, Opcodes& rhs) noexcept(noexcept(lhs.swap(rhs)))
{
    lhs.swap(rhs);
}

inline Editops::Editops(const Opcodes& other)
{
    src_len = other.get_src_len();
    dest_len = other.get_dest_len();
    for (const auto& op : other) {
        switch (op.type) {
        case EditType::None: break;

        case EditType::Replace:
            for (size_t j = 0; j < op.src_end - op.src_begin; j++)
                push_back({EditType::Replace, op.src_begin + j, op.dest_begin + j});
            break;

        case EditType::Insert:
            for (size_t j = 0; j < op.dest_end - op.dest_begin; j++)
                push_back({EditType::Insert, op.src_begin, op.dest_begin + j});
            break;

        case EditType::Delete:
            for (size_t j = 0; j < op.src_end - op.src_begin; j++)
                push_back({EditType::Delete, op.src_begin + j, op.dest_begin});
            break;

        case EditType::Transpose:
        {
            size_t src_count = op.src_end - op.src_begin;
            size_t dest_count = op.dest_end - op.dest_begin;
            if (src_count < 2 || dest_count < 2 || (src_count > 2 && dest_count > 2))
                throw std::invalid_argument("invalid transpose opcode");

            push_back({EditType::Transpose, op.src_begin, op.dest_begin, op.src_end - 1, op.dest_end - 1});
            /* characters between the transposed ones are deleted / inserted */
            for (size_t j = 1; j + 1 < src_count; j++)
                push_back({EditType::Delete, op.src_begin + j, op.dest_begin + 1});
            for (size_t j = 1; j + 1 < dest_count; j++)
                push_back({EditType::Insert, op.src_end - 1, op.dest_begin + j});
            break;
        }
        }
    }
}

inline Opcodes::Opcodes(const Editops& other)
{
    src_len = other.get_src_len();
    dest_len = other.get_dest_len();
    size_t src_pos = 0;
    size_t dest_pos = 0;
    for (size_t i = 0; i < other.size();) {
        if (src_pos < other[i].src_pos || dest_pos < other[i].dest_pos) {
            push_back({EditType::None, src_pos, other[i].src_pos, dest_pos, other[i].dest_pos});
            src_pos = other[i].src_pos;
            dest_pos = other[i].dest_pos;
        }

        if (other[i].type == EditType::Transpose) {
            const EditOp& op = other[i];
            if (op.src_pos2 <= op.src_pos || op.dest_pos2 <= op.dest_pos)
                throw std::invalid_argument("invalid transpose operation");

            size_t deletes = op.src_pos2 - op.src_pos - 1;
            size_t inserts = op.dest_pos2 - op.dest_pos - 1;
            if (deletes != 0 && inserts != 0) throw std::invalid_argument("invalid transpose operation");

            /* opcodes describe the transposed range as one block, so all characters between the
             * transposed ones have to be deleted / inserted by the following operations */
            if (i + deletes + inserts >= other.size())
                throw std::invalid_argument("transpose operation without its deletes / inserts");

            for (size_t j = 1; j <= deletes; ++j) {
                const EditOp& del = other[i + j];
                if (del.type != EditType::Delete || del.src_pos != op.src_pos + j ||
                    del.dest_pos != op.dest_pos + 1)
                    throw std::invalid_argument("transpose operation without its deletes");
            }
            for (size_t j = 1; j <= inserts; ++j) {
                const EditOp& ins = other[i + j];
                if (ins.type != EditType::Insert || ins.src_pos != op.src_pos2 ||
                    ins.dest_pos != op.dest_pos + j)
                    throw std::invalid_argument("transpose operation without its inserts");
            }

            push_back({EditType::Transpose, op.src_pos, op.src_pos2 + 1, op.dest_pos, op.dest_pos2 + 1});
            src_pos = op.src_pos2 + 1;
            dest_pos = op.dest_pos2 + 1;
            i += 1 + deletes + inserts;
            continue;
        }

        /* editops always move forward. Otherwise the operation does not start at the current position */
        if (src_pos != other[i].src_pos || dest_pos != other[i].dest_pos)
            throw std::invalid_argument("List of edit operations invalid");

        size_t src_begin = src_pos;
        size_t dest_begin = dest_pos;
        EditType type = other[i].type;
        do {
            switch (type) {
            case EditType::None: break;

            case EditType::Replace:
                src_pos++;
                dest_pos++;
                break;

            case EditType::Insert: dest_pos++; break;

            case EditType::Delete: src_pos++; break;

            case EditType::Transpose: break; /* handled above */
            }
            i++;
        } while (i < other.size() && other[i].type == type && src_pos == other[i].src_pos &&
                 dest_pos == other[i].dest_pos);

        push_back({type, src_begin, src_pos, dest_begin, dest_pos});
    }

    if (src_pos < other.get_src_len() || dest_pos < other.get_dest_len()) {
        push_back({EditType::None, src_pos, other.get_src_len(), dest_pos, other.get_dest_len()});
    }
}

namespace detail {
template <typename ReturnType, typename InputIt1, typename InputIt2>
ReturnType editops_apply_impl(const Editops& ops, InputIt1 first1, InputIt1 last1, InputIt2 first2,
                              InputIt2 last2)
{
    auto len1 = static_cast<size_t>(std::distance(first1, last1));
    auto len2 = static_cast<size_t>(std::distance(first2, last2));

    /* result is at most len1 + ops.size(): every source character is copied at most once and every
     * Insert adds one character from the destination string */
    ReturnType res_str;
    res_str.resize(len1 + ops.size());
    size_t src_pos = 0;
    size_t dest_pos = 0;

    /* A Transpose exchanges the characters at pending_src1 and pending_src2 of the source string. The
     * character from pending_src2 is written when the Transpose is reached. The one from pending_src1 is
     * written once the source position pending_src2 is reached, so the characters between them are
     * handled by their own operations (or are just copied if they were removed from the editops). */
    bool pending = false;
    size_t pending_src1 = 0;
    size_t pending_src2 = 0;

    auto skip_source = [&]() {
        if (pending && src_pos == pending_src2) pending = false;
        src_pos++;
    };
    auto copy_source = [&]() {
        size_t pos = (pending && src_pos == pending_src2) ? pending_src1 : src_pos;
        res_str[dest_pos++] =
            static_cast<typename ReturnType::value_type>(first1[static_cast<ptrdiff_t>(pos)]);
        skip_source();
    };

    for (const auto& op : ops) {
        /* matches between last and current editop */
        if (src_pos < op.src_pos) {
            if (op.src_pos > len1) throw std::out_of_range("editops do not fit the source string");
            while (src_pos < op.src_pos)
                copy_source();
        }

        switch (op.type) {
        case EditType::None:
        case EditType::Replace:
            if (op.dest_pos >= len2) throw std::out_of_range("editops do not fit the destination string");
            res_str[dest_pos] =
                static_cast<typename ReturnType::value_type>(first2[static_cast<ptrdiff_t>(op.dest_pos)]);
            skip_source();
            dest_pos++;
            break;
        case EditType::Insert:
            if (op.dest_pos >= len2) throw std::out_of_range("editops do not fit the destination string");
            res_str[dest_pos] =
                static_cast<typename ReturnType::value_type>(first2[static_cast<ptrdiff_t>(op.dest_pos)]);
            dest_pos++;
            break;
        case EditType::Delete: skip_source(); break;
        case EditType::Transpose:
            if (op.src_pos2 <= op.src_pos || op.src_pos2 >= len1)
                throw std::out_of_range("editops do not fit the source string");
            if (pending || src_pos != op.src_pos)
                throw std::invalid_argument("editops are not sorted or transpositions overlap");

            res_str[dest_pos++] =
                static_cast<typename ReturnType::value_type>(first1[static_cast<ptrdiff_t>(op.src_pos2)]);
            pending = true;
            pending_src1 = op.src_pos;
            pending_src2 = op.src_pos2;
            src_pos++;
            break;
        }
    }

    /* matches after the last editop */
    while (src_pos < len1)
        copy_source();

    res_str.resize(dest_pos);
    return res_str;
}

template <typename ReturnType, typename InputIt1, typename InputIt2>
ReturnType opcodes_apply_impl(const Opcodes& ops, InputIt1 first1, InputIt1 last1, InputIt2 first2,
                              InputIt2 last2)
{
    auto len1 = static_cast<size_t>(std::distance(first1, last1));
    auto len2 = static_cast<size_t>(std::distance(first2, last2));

    ReturnType res_str;
    res_str.resize(len1 + len2);
    size_t dest_pos = 0;

    /* opcodes generated by the library never overlap, so len1 + len2 is sufficient for them. User
     * constructed opcodes might overlap, so the buffer grows when required. */
    auto ensure_space = [&](size_t count) {
        if (count > res_str.size() - dest_pos) res_str.resize(std::max(res_str.size() * 2, dest_pos + count));
    };

    for (const auto& op : ops) {
        switch (op.type) {
        case EditType::None:
            if (op.src_end > len1) throw std::out_of_range("opcodes do not fit the source string");
            if (op.src_begin < op.src_end) {
                ensure_space(op.src_end - op.src_begin);
                for (auto i = op.src_begin; i < op.src_end; ++i) {
                    res_str[dest_pos++] =
                        static_cast<typename ReturnType::value_type>(first1[static_cast<ptrdiff_t>(i)]);
                }
            }
            break;
        case EditType::Replace:
        case EditType::Insert:
        case EditType::Transpose:
            if (op.dest_end > len2) throw std::out_of_range("opcodes do not fit the destination string");
            if (op.dest_begin < op.dest_end) {
                ensure_space(op.dest_end - op.dest_begin);
                for (auto i = op.dest_begin; i < op.dest_end; ++i) {
                    res_str[dest_pos++] =
                        static_cast<typename ReturnType::value_type>(first2[static_cast<ptrdiff_t>(i)]);
                }
            }
            break;
        case EditType::Delete: break;
        }
    }

    res_str.resize(dest_pos);
    return res_str;
}

} // namespace detail

template <typename ReturnType, typename InputIt1, typename InputIt2>
ReturnType Editops::apply(InputIt1 first1, InputIt1 last1, InputIt2 first2, InputIt2 last2) const
{
    return detail::editops_apply_impl<ReturnType>(*this, first1, last1, first2, last2);
}

template <typename ReturnType, typename Sentence1, typename Sentence2>
ReturnType Editops::apply(const Sentence1& s1, const Sentence2& s2) const
{
    return detail::editops_apply_impl<ReturnType>(*this, detail::to_begin(s1), detail::to_end(s1),
                                                  detail::to_begin(s2), detail::to_end(s2));
}

template <typename ReturnType, typename InputIt1, typename InputIt2>
ReturnType Opcodes::apply(InputIt1 first1, InputIt1 last1, InputIt2 first2, InputIt2 last2) const
{
    return detail::opcodes_apply_impl<ReturnType>(*this, first1, last1, first2, last2);
}

template <typename ReturnType, typename Sentence1, typename Sentence2>
ReturnType Opcodes::apply(const Sentence1& s1, const Sentence2& s2) const
{
    return detail::opcodes_apply_impl<ReturnType>(*this, detail::to_begin(s1), detail::to_end(s1),
                                                  detail::to_begin(s2), detail::to_end(s2));
}

} // namespace rapidfuzz

#include <algorithm>

namespace rapidfuzz {
namespace detail {

template <typename InputIt>
class SplittedSentenceView {
public:
    using CharT = iter_value_t<InputIt>;

    SplittedSentenceView(RangeVec<InputIt> sentence) noexcept(
        std::is_nothrow_move_constructible<RangeVec<InputIt>>::value)
        : m_sentence(std::move(sentence))
    {}

    size_t dedupe();
    size_t size() const;

    size_t length() const
    {
        return size();
    }

    bool empty() const
    {
        return m_sentence.empty();
    }

    size_t word_count() const
    {
        return m_sentence.size();
    }

    std::vector<CharT> join() const;

    const RangeVec<InputIt>& words() const
    {
        return m_sentence;
    }

private:
    RangeVec<InputIt> m_sentence;
};

template <typename InputIt>
size_t SplittedSentenceView<InputIt>::dedupe()
{
    size_t old_word_count = word_count();
    m_sentence.erase(std::unique(m_sentence.begin(), m_sentence.end()), m_sentence.end());
    return old_word_count - word_count();
}

template <typename InputIt>
size_t SplittedSentenceView<InputIt>::size() const
{
    if (m_sentence.empty()) return 0;

    // there is a whitespace between each word
    size_t result = m_sentence.size() - 1;
    for (const auto& word : m_sentence) {
        result += static_cast<size_t>(std::distance(word.begin(), word.end()));
    }

    return result;
}

template <typename InputIt>
auto SplittedSentenceView<InputIt>::join() const -> std::vector<CharT>
{
    if (m_sentence.empty()) {
        return std::vector<CharT>();
    }

    auto sentence_iter = m_sentence.begin();
    std::vector<CharT> joined;
    joined.reserve(size());
    joined.insert(joined.end(), sentence_iter->begin(), sentence_iter->end());
    ++sentence_iter;
    for (; sentence_iter != m_sentence.end(); ++sentence_iter) {
        joined.push_back(0x20);
        joined.insert(joined.end(), sentence_iter->begin(), sentence_iter->end());
    }
    return joined;
}

} // namespace detail
} // namespace rapidfuzz

#include <algorithm>
#include <stddef.h>
#include <stdexcept>
#include <stdint.h>
#include <vector>

namespace rapidfuzz {

/** @defgroup Types Types */

struct StringAffix {
    size_t prefix_len;
    size_t suffix_len;
};

/**
 * @brief Costs of the edit operations used by the Levenshtein distance
 * @ingroup Types
 */
struct LevenshteinWeightTable {
    size_t insert_cost;  /**< cost of inserting a character */
    size_t delete_cost;  /**< cost of deleting a character */
    size_t replace_cost; /**< cost of replacing a character by another one */
};

/**
 * @brief Scores used by the Smith-Waterman algorithm
 *
 * match has to be positive, while mismatch and gap can't be. They are 32 bit, so the score of two sequences,
 * which is calculated as int64_t, can't overflow as long as the shorter one has less than 2^32 elements.
 * It is returned as size_t, so match * min(len1, len2) has to fit into size_t as well.
 * @ingroup Types
 */
struct SmithWatermanWeightTable {
    int32_t match;    /**< score of two matching characters, has to be positive */
    int32_t mismatch; /**< score of two different characters, can't be positive */
    int32_t gap;      /**< score of a gap in one of the sequences, can't be positive */
};

/**
 * @brief Score of an alignment together with the parts of both sequences that it covers
 * @ingroup Types
 */
template <typename T>
struct ScoreAlignment {
    T score;           /**< resulting score of the algorithm */
    size_t src_start;  /**< index into the source string */
    size_t src_end;    /**< index into the source string */
    size_t dest_start; /**< index into the destination string */
    size_t dest_end;   /**< index into the destination string */

    ScoreAlignment() : score(T()), src_start(0), src_end(0), dest_start(0), dest_end(0)
    {}

    ScoreAlignment(T score_, size_t src_start_, size_t src_end_, size_t dest_start_, size_t dest_end_)
        : score(score_),
          src_start(src_start_),
          src_end(src_end_),
          dest_start(dest_start_),
          dest_end(dest_end_)
    {}
};

template <typename T>
inline bool operator==(const ScoreAlignment<T>& a, const ScoreAlignment<T>& b)
{
    return (a.score == b.score) && (a.src_start == b.src_start) && (a.src_end == b.src_end) &&
           (a.dest_start == b.dest_start) && (a.dest_end == b.dest_end);
}

} // namespace rapidfuzz

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <limits>
#include <type_traits>

#if defined(__APPLE__) && !defined(_LIBCPP_HAS_C11_FEATURES)
#    include <mm_malloc.h>
#endif

namespace rapidfuzz {
namespace detail {

template <typename InputIt1, typename InputIt2, typename InputIt3>
struct DecomposedSet {
    SplittedSentenceView<InputIt1> difference_ab;
    SplittedSentenceView<InputIt2> difference_ba;
    SplittedSentenceView<InputIt3> intersection;
    DecomposedSet(SplittedSentenceView<InputIt1> diff_ab, SplittedSentenceView<InputIt2> diff_ba,
                  SplittedSentenceView<InputIt3> intersect)
        : difference_ab(std::move(diff_ab)),
          difference_ba(std::move(diff_ba)),
          intersection(std::move(intersect))
    {}
};

static inline size_t abs_diff(size_t a, size_t b)
{
    return a > b ? a - b : b - a;
}

template <typename TO, typename FROM>
TO opt_static_cast(const FROM& value)
{
    /* calling the cast through this template function somehow avoids useless cast warnings */
    return static_cast<TO>(value);
}

/*
 * Inlinable replacement for std::nextafter(x, -/+inf) (a libm call). NaN and inf cutoffs are not
 * allowed: unlike std::nextafter, they are not special-cased and give an unspecified result.
 */
static inline double cutoff_step_down(double x)
{
    uint64_t bits;
    std::memcpy(&bits, &x, sizeof(bits));
    if ((bits & 0x7FFFFFFFFFFFFFFFULL) == 0) return -std::numeric_limits<double>::denorm_min();
    bits = (bits >> 63) ? bits + 1 : bits - 1;
    std::memcpy(&x, &bits, sizeof(x));
    return x;
}

static inline double cutoff_step_up(double x)
{
    uint64_t bits;
    std::memcpy(&bits, &x, sizeof(bits));
    if ((bits & 0x7FFFFFFFFFFFFFFFULL) == 0) return std::numeric_limits<double>::denorm_min();
    bits = (bits >> 63) ? bits - 1 : bits + 1;
    std::memcpy(&x, &bits, sizeof(x));
    return x;
}

/* lower bound (percent, 0-100) -> lower bound (normalized similarity, 0-1) */
static inline double cutoff_percent_to_norm_sim(double percent_cutoff)
{
    return std::max(0.0, cutoff_step_down(percent_cutoff / 100.0));
}

/* lower bound (normalized similarity) -> upper bound (normalized distance) */
static inline double cutoff_norm_sim_to_norm_dist(double norm_sim_cutoff)
{
    return std::min(1.0, std::max(0.0, 1.0 - cutoff_step_down(norm_sim_cutoff)));
}

/* lower bound (percent) -> upper bound (normalized distance) */
static inline double cutoff_percent_to_norm_dist(double percent_cutoff)
{
    return cutoff_norm_sim_to_norm_dist(cutoff_percent_to_norm_sim(percent_cutoff));
}

/* upper bound (normalized distance) -> upper bound (distance) */
template <typename T>
static inline rapidfuzz::rf_enable_if_t<std::is_floating_point<T>::value, T>
cutoff_norm_dist_to_dist(T maximum, double norm_dist_cutoff)
{
    double dist = cutoff_step_up(static_cast<double>(maximum) * norm_dist_cutoff);
    return static_cast<T>(std::min(static_cast<double>(maximum), dist));
}

template <typename T>
static inline rapidfuzz::rf_enable_if_t<!std::is_floating_point<T>::value, T>
cutoff_norm_dist_to_dist(T maximum, double norm_dist_cutoff)
{
    double dist = cutoff_step_up(static_cast<double>(maximum) * norm_dist_cutoff);
    /* clamped to [0, maximum], so truncation is equivalent to floor and avoids the call */
    return static_cast<T>(std::max(0.0, std::min(static_cast<double>(maximum), dist)));
}

/* lower bound of a score -> lower bound of the score before it is multiplied by scale */
static inline double cutoff_unscale(double score_cutoff, double scale)
{
    return cutoff_step_down(score_cutoff / scale);
}

/* lower bound (percent) -> upper bound (distance) */
template <typename T>
static inline T cutoff_percent_to_dist(T maximum, double percent_cutoff)
{
    return cutoff_norm_dist_to_dist(maximum, cutoff_percent_to_norm_dist(percent_cutoff));
}

/* upper bound (distance) -> lower bound (similarity) */
template <typename T>
static inline rapidfuzz::rf_enable_if_t<std::is_floating_point<T>::value, T> cutoff_dist_to_sim(T maximum,
                                                                                                T dist_cutoff)
{
    return std::max(static_cast<T>(0), static_cast<T>(maximum - cutoff_step_up(dist_cutoff)));
}

template <typename T>
static inline rapidfuzz::rf_enable_if_t<!std::is_floating_point<T>::value, T>
cutoff_dist_to_sim(T maximum, T dist_cutoff)
{
    return maximum - dist_cutoff;
}

template <typename InputIt1, typename InputIt2>
DecomposedSet<InputIt1, InputIt2, InputIt1> set_decomposition(SplittedSentenceView<InputIt1> a,
                                                              SplittedSentenceView<InputIt2> b);

template <typename InputIt1, typename InputIt2>
StringAffix remove_common_affix(Range<InputIt1>& s1, Range<InputIt2>& s2);

template <typename InputIt1, typename InputIt2>
size_t remove_common_prefix(Range<InputIt1>& s1, Range<InputIt2>& s2);

template <typename InputIt1, typename InputIt2>
size_t remove_common_suffix(Range<InputIt1>& s1, Range<InputIt2>& s2);

/* raw pointers are always returned as pointers to const (see canonical_iterator) */
template <typename InputIt, typename CharT = iter_value_t<InputIt>>
SplittedSentenceView<canonical_iterator_t<InputIt>> sorted_split(InputIt first, InputIt last);

static inline void* rf_aligned_alloc(size_t alignment, size_t size)
{
#if defined(_WIN32)
    return _aligned_malloc(size, alignment);
#elif defined(__APPLE__) && !defined(_LIBCPP_HAS_C11_FEATURES)
    return _mm_malloc(size, alignment);
#elif defined(__ANDROID__) && __ANDROID_API__ > 16
    void* ptr = nullptr;
    return posix_memalign(&ptr, alignment, size) ? nullptr : ptr;
#else
    return aligned_alloc(alignment, size);
#endif
}

static inline void rf_aligned_free(void* ptr)
{
#if defined(_WIN32)
    _aligned_free(ptr);
#elif defined(__APPLE__) && !defined(_LIBCPP_HAS_C11_FEATURES)
    _mm_free(ptr);
#else
    free(ptr);
#endif
}

} // namespace detail
} // namespace rapidfuzz

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <iterator>
#include <type_traits>
#include <utility>

namespace rapidfuzz {
namespace detail {

template <typename InputIt1, typename InputIt2>
DecomposedSet<InputIt1, InputIt2, InputIt1> set_decomposition(SplittedSentenceView<InputIt1> a,
                                                              SplittedSentenceView<InputIt2> b)
{
    a.dedupe();
    b.dedupe();

    RangeVec<InputIt1> intersection;
    RangeVec<InputIt1> difference_ab;
    RangeVec<InputIt2> difference_ba = b.words();

    for (const auto& current_a : a.words()) {
        auto element_b = std::find(difference_ba.begin(), difference_ba.end(), current_a);

        if (element_b != difference_ba.end()) {
            difference_ba.erase(element_b);
            intersection.push_back(current_a);
        }
        else {
            difference_ab.push_back(current_a);
        }
    }

    return {std::move(difference_ab), std::move(difference_ba), std::move(intersection)};
}

template <class InputIt1, class InputIt2>
std::pair<InputIt1, InputIt2> rf_mismatch(InputIt1 first1, InputIt1 last1, InputIt2 first2, InputIt2 last2)
{
    while (first1 != last1 && first2 != last2 && *first1 == *first2)
        ++first1, ++first2;

    return std::make_pair(first1, first2);
}

/**
 * @brief length of the common prefix of [a, a + limit) and [b, b + limit)
 */
template <typename InputIt1, typename InputIt2>
size_t common_prefix_length(InputIt1 a, InputIt2 b, size_t limit)
{
    size_t i = 0;
    while (i < limit && a[i] == b[i])
        ++i;
    return i;
}

#if defined(RAPIDFUZZ_SIMD)
#    if defined(RAPIDFUZZ_AVX2)
namespace cmp_simd = ::rapidfuzz::detail::simd_avx2;
#    elif defined(RAPIDFUZZ_NEON)
namespace cmp_simd = ::rapidfuzz::detail::simd_neon;
#    else
namespace cmp_simd = ::rapidfuzz::detail::simd_sse2;
#    endif
#endif

/* Number of equal characters before the first difference / after the last difference in two words */
template <typename CharT>
inline size_t leading_equal_chars(uint64_t diff)
{
#if defined(RAPIDFUZZ_BIG_ENDIAN)
    return countl_zero(diff) / (8 * sizeof(CharT));
#else
    return countr_zero(diff) / (8 * sizeof(CharT));
#endif
}

template <typename CharT>
inline size_t trailing_equal_chars(uint64_t diff)
{
#if defined(RAPIDFUZZ_BIG_ENDIAN)
    return countr_zero(diff) / (8 * sizeof(CharT));
#else
    return countl_zero(diff) / (8 * sizeof(CharT));
#endif
}

template <typename CharT>
RAPIDFUZZ_NOINLINE size_t common_prefix_length_long(const CharT* a, const CharT* b, size_t limit)
{
    constexpr size_t chars_per_word = sizeof(uint64_t) / sizeof(CharT);

    size_t i = 0;
#if defined(RAPIDFUZZ_SIMD)
    {
        /* the first differing byte is in the first differing character, independent of byte order */
        using vec = cmp_simd::native_simd<uint8_t>;
        constexpr size_t chars_per_vec = vec::size / sizeof(CharT);
        for (; i + chars_per_vec <= limit; i += chars_per_vec) {
            auto different = ~cmp_simd::lane_bits(vec(a + i) == vec(b + i));
            if (different.any()) return i + different.first_set() / sizeof(CharT);
        }
    }
#endif
    for (; i + chars_per_word <= limit; i += chars_per_word) {
        uint64_t x, y;
        std::memcpy(&x, a + i, sizeof(x));
        std::memcpy(&y, b + i, sizeof(y));
        uint64_t diff = x ^ y;
        if (diff != 0) return i + leading_equal_chars<CharT>(diff);
    }

    while (i < limit && a[i] == b[i])
        ++i;
    return i;
}

template <typename CharT,
          typename = rapidfuzz::rf_enable_if_t<std::is_integral<CharT>::value && sizeof(CharT) <= 8>>
inline size_t common_prefix_length(const CharT* a, const CharT* b, size_t limit)
{
    constexpr size_t chars_per_word = sizeof(uint64_t) / sizeof(CharT);

    if (limit >= chars_per_word) {
        uint64_t x, y;
        std::memcpy(&x, a, sizeof(x));
        std::memcpy(&y, b, sizeof(y));
        uint64_t diff = x ^ y;
        if (diff != 0) return leading_equal_chars<CharT>(diff);
        return chars_per_word +
               common_prefix_length_long(a + chars_per_word, b + chars_per_word, limit - chars_per_word);
    }

    size_t i = 0;
    while (i < limit && a[i] == b[i])
        ++i;
    return i;
}

template <typename CharT>
RAPIDFUZZ_NOINLINE size_t common_suffix_length_long(const CharT* a_end, const CharT* b_end, size_t limit)
{
    constexpr size_t chars_per_word = sizeof(uint64_t) / sizeof(CharT);

    size_t i = 0;
#if defined(RAPIDFUZZ_SIMD)
    {
        using vec = cmp_simd::native_simd<uint8_t>;
        constexpr size_t chars_per_vec = vec::size / sizeof(CharT);
        for (; i + chars_per_vec <= limit; i += chars_per_vec) {
            auto different =
                ~cmp_simd::lane_bits(vec(a_end - i - chars_per_vec) == vec(b_end - i - chars_per_vec));
            if (different.any()) return i + (vec::size - 1 - different.last_set()) / sizeof(CharT);
        }
    }
#endif
    for (; i + chars_per_word <= limit; i += chars_per_word) {
        uint64_t x, y;
        std::memcpy(&x, a_end - i - chars_per_word, sizeof(x));
        std::memcpy(&y, b_end - i - chars_per_word, sizeof(y));
        uint64_t diff = x ^ y;
        if (diff != 0) return i + trailing_equal_chars<CharT>(diff);
    }

    while (i < limit && a_end[-static_cast<ptrdiff_t>(i) - 1] == b_end[-static_cast<ptrdiff_t>(i) - 1])
        ++i;
    return i;
}

template <typename CharT,
          typename = rapidfuzz::rf_enable_if_t<std::is_integral<CharT>::value && sizeof(CharT) <= 8>>
inline size_t common_suffix_length(const CharT* a_end, const CharT* b_end, size_t limit)
{
    constexpr size_t chars_per_word = sizeof(uint64_t) / sizeof(CharT);

    if (limit >= chars_per_word) {
        uint64_t x, y;
        std::memcpy(&x, a_end - chars_per_word, sizeof(x));
        std::memcpy(&y, b_end - chars_per_word, sizeof(y));
        uint64_t diff = x ^ y;
        if (diff != 0) return trailing_equal_chars<CharT>(diff);
        return chars_per_word + common_suffix_length_long(a_end - chars_per_word, b_end - chars_per_word,
                                                          limit - chars_per_word);
    }

    size_t i = 0;
    while (i < limit && a_end[-static_cast<ptrdiff_t>(i) - 1] == b_end[-static_cast<ptrdiff_t>(i) - 1])
        ++i;
    return i;
}

/* the word based comparison can be used for pointers to the same integral type of at most 8 bytes */
template <typename InputIt1, typename InputIt2, typename = void>
struct use_word_compare : std::false_type {};

template <typename CharT1, typename CharT2>
struct use_word_compare<CharT1*, CharT2*,
                        rapidfuzz::rf_enable_if_t<std::is_integral<CharT1>::value && sizeof(CharT1) <= 8 &&
                                                  std::is_same<typename std::remove_cv<CharT1>::type,
                                                               typename std::remove_cv<CharT2>::type>::value>>
    : std::true_type {};

template <typename InputIt1, typename InputIt2>
rapidfuzz::rf_enable_if_t<!use_word_compare<InputIt1, InputIt2>::value, size_t>
common_prefix_range(InputIt1 first1, InputIt1 last1, InputIt2 first2, InputIt2 last2)
{
    return static_cast<size_t>(std::distance(first1, rf_mismatch(first1, last1, first2, last2).first));
}

template <typename InputIt1, typename InputIt2>
rapidfuzz::rf_enable_if_t<use_word_compare<InputIt1, InputIt2>::value, size_t>
common_prefix_range(InputIt1 first1, InputIt1 last1, InputIt2 first2, InputIt2 last2)
{
    size_t limit = static_cast<size_t>(std::min(last1 - first1, last2 - first2));
    return common_prefix_length(static_cast<const iter_value_t<InputIt1>*>(first1),
                                static_cast<const iter_value_t<InputIt1>*>(first2), limit);
}

template <typename InputIt1, typename InputIt2>
rapidfuzz::rf_enable_if_t<!use_word_compare<InputIt1, InputIt2>::value, size_t>
common_suffix_range(InputIt1 first1, InputIt1 last1, InputIt2 first2, InputIt2 last2)
{
    std::reverse_iterator<InputIt1> rfirst1(last1);
    return static_cast<size_t>(std::distance(
        rfirst1, rf_mismatch(rfirst1, std::reverse_iterator<InputIt1>(first1),
                             std::reverse_iterator<InputIt2>(last2), std::reverse_iterator<InputIt2>(first2))
                     .first));
}

template <typename InputIt1, typename InputIt2>
rapidfuzz::rf_enable_if_t<use_word_compare<InputIt1, InputIt2>::value, size_t>
common_suffix_range(InputIt1 first1, InputIt1 last1, InputIt2 first2, InputIt2 last2)
{
    size_t limit = static_cast<size_t>(std::min(last1 - first1, last2 - first2));
    return common_suffix_length(static_cast<const iter_value_t<InputIt1>*>(last1),
                                static_cast<const iter_value_t<InputIt1>*>(last2), limit);
}

/**
 * Removes common prefix of two string views
 */
template <typename InputIt1, typename InputIt2>
size_t remove_common_prefix(Range<InputIt1>& s1, Range<InputIt2>& s2)
{
    size_t prefix = common_prefix_range(std::begin(s1), std::end(s1), std::begin(s2), std::end(s2));
    s1.remove_prefix(prefix);
    s2.remove_prefix(prefix);
    return prefix;
}

/**
 * Removes common suffix of two string views
 */
template <typename InputIt1, typename InputIt2>
size_t remove_common_suffix(Range<InputIt1>& s1, Range<InputIt2>& s2)
{
    size_t suffix = common_suffix_range(std::begin(s1), std::end(s1), std::begin(s2), std::end(s2));
    s1.remove_suffix(suffix);
    s2.remove_suffix(suffix);
    return suffix;
}

/**
 * Removes common affix of two string views
 */
template <typename InputIt1, typename InputIt2>
StringAffix remove_common_affix(Range<InputIt1>& s1, Range<InputIt2>& s2)
{
    return StringAffix{remove_common_prefix(s1, s2), remove_common_suffix(s1, s2)};
}

template <typename, typename = void>
struct is_space_dispatch_tag : std::integral_constant<int, 0> {};

template <typename CharT>
struct is_space_dispatch_tag<CharT, typename std::enable_if<sizeof(CharT) == 1>::type>
    : std::integral_constant<int, 1> {};

/*
 * Implementation of is_space for char types that are at least 2 Byte in size
 */
template <typename CharT>
bool is_space_impl(const CharT ch, std::integral_constant<int, 0>)
{
    switch (ch) {
    case 0x0009:
    case 0x000A:
    case 0x000B:
    case 0x000C:
    case 0x000D:
    case 0x001C:
    case 0x001D:
    case 0x001E:
    case 0x001F:
    case 0x0020:
    case 0x0085:
    case 0x00A0:
    case 0x1680:
    case 0x2000:
    case 0x2001:
    case 0x2002:
    case 0x2003:
    case 0x2004:
    case 0x2005:
    case 0x2006:
    case 0x2007:
    case 0x2008:
    case 0x2009:
    case 0x200A:
    case 0x2028:
    case 0x2029:
    case 0x202F:
    case 0x205F:
    case 0x3000: return true;
    }
    return false;
}

/*
 * Implementation of is_space for char types that are 1 Byte in size
 */
template <typename CharT>
bool is_space_impl(const CharT ch, std::integral_constant<int, 1>)
{
    /* cast to unsigned, so the case labels are in range for (signed) char */
    switch (static_cast<unsigned char>(ch)) {
    case 0x0009:
    case 0x000A:
    case 0x000B:
    case 0x000C:
    case 0x000D:
    case 0x001C:
    case 0x001D:
    case 0x001E:
    case 0x001F:
    case 0x0020:
    case 0x0085:
    case 0x00A0: return true;
    }
    return false;
}

/*
 * checks whether unicode characters have the bidirectional
 * type 'WS', 'B' or 'S' or the category 'Zs'
 */
template <typename CharT>
bool is_space(const CharT ch)
{
    return is_space_impl(ch, is_space_dispatch_tag<CharT>{});
}

template <typename InputIt, typename CharT>
SplittedSentenceView<canonical_iterator_t<InputIt>> sorted_split(InputIt first_, InputIt last_)
{
    using Iter = canonical_iterator_t<InputIt>;
    Iter first = first_;
    Iter last = last_;
    RangeVec<Iter> splitted;
    auto second = first;

    for (; first != last; first = second + 1) {
        second = std::find_if(first, last, is_space<CharT>);

        if (first != second) {
            splitted.emplace_back(first, second);
        }

        if (second == last) break;
    }

    std::sort(splitted.begin(), splitted.end());

    return SplittedSentenceView<Iter>(std::move(splitted));
}

} // namespace detail
} // namespace rapidfuzz

#include <algorithm>
#include <cmath>
#include <limits>
#include <type_traits>

namespace rapidfuzz {
namespace detail {

template <typename T, typename... Args>
struct NormalizedMetricBase {
    template <typename InputIt1, typename InputIt2,
              typename = rapidfuzz::rf_enable_if_t<!std::is_same<InputIt2, double>::value>>
    static double normalized_distance(InputIt1 first1, InputIt1 last1, InputIt2 first2, InputIt2 last2,
                                      Args... args, double score_cutoff, double score_hint)
    {
        return T::_normalized_distance(make_range(first1, last1), make_range(first2, last2),
                                       std::forward<Args>(args)..., score_cutoff, score_hint);
    }

    template <typename Sentence1, typename Sentence2>
    static double normalized_distance(const Sentence1& s1, const Sentence2& s2, Args... args,
                                      double score_cutoff, double score_hint)
    {
        return T::_normalized_distance(make_range(s1), make_range(s2), std::forward<Args>(args)...,
                                       score_cutoff, score_hint);
    }

    template <typename InputIt1, typename InputIt2,
              typename = rapidfuzz::rf_enable_if_t<!std::is_same<InputIt2, double>::value>>
    static double normalized_similarity(InputIt1 first1, InputIt1 last1, InputIt2 first2, InputIt2 last2,
                                        Args... args, double score_cutoff, double score_hint)
    {
        return _normalized_similarity(make_range(first1, last1), make_range(first2, last2),
                                      std::forward<Args>(args)..., score_cutoff, score_hint);
    }

    template <typename Sentence1, typename Sentence2>
    static double normalized_similarity(const Sentence1& s1, const Sentence2& s2, Args... args,
                                        double score_cutoff, double score_hint)
    {
        return _normalized_similarity(make_range(s1), make_range(s2), std::forward<Args>(args)...,
                                      score_cutoff, score_hint);
    }

protected:
    template <typename InputIt1, typename InputIt2>
    static double _normalized_distance(const Range<InputIt1>& s1, const Range<InputIt2>& s2, Args... args,
                                       double score_cutoff, double score_hint)
    {
        auto maximum = T::maximum(s1, s2, args...);
        auto cutoff_distance = cutoff_norm_dist_to_dist(maximum, score_cutoff);
        auto hint_distance = cutoff_norm_dist_to_dist(maximum, score_hint);
        auto dist = T::_distance(s1, s2, std::forward<Args>(args)..., cutoff_distance, hint_distance);
        double norm_dist = (maximum != 0) ? static_cast<double>(dist) / static_cast<double>(maximum) : 0.0;
        return (norm_dist <= score_cutoff) ? norm_dist : 1.0;
    }

    template <typename InputIt1, typename InputIt2>
    static double _normalized_similarity(const Range<InputIt1>& s1, const Range<InputIt2>& s2, Args... args,
                                         double score_cutoff, double score_hint)
    {
        double cutoff_score = cutoff_norm_sim_to_norm_dist(score_cutoff);
        double hint_score = cutoff_norm_sim_to_norm_dist(score_hint);
        double norm_dist =
            T::_normalized_distance(s1, s2, std::forward<Args>(args)..., cutoff_score, hint_score);
        double norm_sim = 1.0 - norm_dist;
        return (norm_sim >= score_cutoff) ? norm_sim : 0.0;
    }

    NormalizedMetricBase()
    {}
    friend T;
};

template <typename T, typename ResType, int64_t WorstSimilarity, int64_t WorstDistance, typename... Args>
struct DistanceBase : public NormalizedMetricBase<T, Args...> {
    template <typename InputIt1, typename InputIt2,
              typename = rapidfuzz::rf_enable_if_t<!std::is_same<InputIt2, double>::value>>
    static ResType distance(InputIt1 first1, InputIt1 last1, InputIt2 first2, InputIt2 last2, Args... args,
                            ResType score_cutoff, ResType score_hint)
    {
        return T::_distance(make_range(first1, last1), make_range(first2, last2), std::forward<Args>(args)...,
                            score_cutoff, score_hint);
    }

    template <typename Sentence1, typename Sentence2>
    static ResType distance(const Sentence1& s1, const Sentence2& s2, Args... args, ResType score_cutoff,
                            ResType score_hint)
    {
        return T::_distance(make_range(s1), make_range(s2), std::forward<Args>(args)..., score_cutoff,
                            score_hint);
    }

    template <typename InputIt1, typename InputIt2,
              typename = rapidfuzz::rf_enable_if_t<!std::is_same<InputIt2, double>::value>>
    static ResType similarity(InputIt1 first1, InputIt1 last1, InputIt2 first2, InputIt2 last2, Args... args,
                              ResType score_cutoff, ResType score_hint)
    {
        return _similarity(make_range(first1, last1), make_range(first2, last2), std::forward<Args>(args)...,
                           score_cutoff, score_hint);
    }

    template <typename Sentence1, typename Sentence2>
    static ResType similarity(const Sentence1& s1, const Sentence2& s2, Args... args, ResType score_cutoff,
                              ResType score_hint)
    {
        return _similarity(make_range(s1), make_range(s2), std::forward<Args>(args)..., score_cutoff,
                           score_hint);
    }

protected:
    template <typename InputIt1, typename InputIt2>
    static ResType _similarity(Range<InputIt1> s1, Range<InputIt2> s2, Args... args, ResType score_cutoff,
                               ResType score_hint)
    {
        auto maximum = T::maximum(s1, s2, args...);
        if (score_cutoff > maximum) return 0;

        score_hint = std::min(score_cutoff, score_hint);
        ResType cutoff_distance = maximum - score_cutoff;
        ResType hint_distance = maximum - score_hint;
        ResType dist = T::_distance(s1, s2, std::forward<Args>(args)..., cutoff_distance, hint_distance);
        ResType sim = maximum - dist;
        return (sim >= score_cutoff) ? sim : 0;
    }

    DistanceBase()
    {}
    friend T;
};

template <typename T, typename ResType, int64_t WorstSimilarity, int64_t WorstDistance, typename... Args>
struct SimilarityBase : public NormalizedMetricBase<T, Args...> {
    template <typename InputIt1, typename InputIt2,
              typename = rapidfuzz::rf_enable_if_t<!std::is_same<InputIt2, double>::value>>
    static ResType distance(InputIt1 first1, InputIt1 last1, InputIt2 first2, InputIt2 last2, Args... args,
                            ResType score_cutoff, ResType score_hint)
    {
        return _distance(make_range(first1, last1), make_range(first2, last2), std::forward<Args>(args)...,
                         score_cutoff, score_hint);
    }

    template <typename Sentence1, typename Sentence2>
    static ResType distance(const Sentence1& s1, const Sentence2& s2, Args... args, ResType score_cutoff,
                            ResType score_hint)
    {
        return _distance(make_range(s1), make_range(s2), std::forward<Args>(args)..., score_cutoff,
                         score_hint);
    }

    template <typename InputIt1, typename InputIt2,
              typename = rapidfuzz::rf_enable_if_t<!std::is_same<InputIt2, double>::value>>
    static ResType similarity(InputIt1 first1, InputIt1 last1, InputIt2 first2, InputIt2 last2, Args... args,
                              ResType score_cutoff, ResType score_hint)
    {
        return T::_similarity(make_range(first1, last1), make_range(first2, last2),
                              std::forward<Args>(args)..., score_cutoff, score_hint);
    }

    template <typename Sentence1, typename Sentence2>
    static ResType similarity(const Sentence1& s1, const Sentence2& s2, Args... args, ResType score_cutoff,
                              ResType score_hint)
    {
        return T::_similarity(make_range(s1), make_range(s2), std::forward<Args>(args)..., score_cutoff,
                              score_hint);
    }

protected:
    template <typename InputIt1, typename InputIt2>
    static ResType _distance(const Range<InputIt1>& s1, const Range<InputIt2>& s2, Args... args,
                             ResType score_cutoff, ResType score_hint)
    {
        auto maximum = T::maximum(s1, s2, args...);
        ResType cutoff_similarity = (maximum >= score_cutoff)
                                        ? cutoff_dist_to_sim<ResType>(maximum, score_cutoff)
                                        : static_cast<ResType>(WorstSimilarity);
        ResType hint_similarity = (maximum >= score_hint) ? cutoff_dist_to_sim<ResType>(maximum, score_hint)
                                                          : static_cast<ResType>(WorstSimilarity);
        ResType sim = T::_similarity(s1, s2, std::forward<Args>(args)..., cutoff_similarity, hint_similarity);
        ResType dist = maximum - sim;
        return _apply_distance_score_cutoff(dist, score_cutoff);
    }

    template <typename U>
    static rapidfuzz::rf_enable_if_t<std::is_floating_point<U>::value, U>
    _apply_distance_score_cutoff(U score, U score_cutoff)
    {
        return (score <= score_cutoff) ? score : 1.0;
    }

    template <typename U>
    static rapidfuzz::rf_enable_if_t<!std::is_floating_point<U>::value, U>
    _apply_distance_score_cutoff(U score, U score_cutoff)
    {
        return (score <= score_cutoff) ? score : score_cutoff + 1;
    }

    SimilarityBase()
    {}
    friend T;
};

template <typename T>
struct CachedNormalizedMetricBase {
    /**
     * @brief Overload taking the second sequence as iterator range `[first2, last2)`.
     */
    template <typename InputIt2>
    double normalized_distance(InputIt2 first2, InputIt2 last2, double score_cutoff = 1.0,
                               double score_hint = 1.0) const
    {
        const T& derived = static_cast<const T&>(*this);
        return derived._normalized_distance(make_range(first2, last2), score_cutoff, score_hint);
    }

    /**
     * @brief Calculates the normalized distance between the stored sequence and `s2`.
     * @tparam Sentence2 sequence type with begin() and end()
     * @param s2 second sequence
     * @param score_cutoff Score threshold as a float between 0 and 1.0. For a distance > score_cutoff 1.0 is
     * returned instead. Default deactivates this behaviour.
     * @param score_hint Expected result. Only used to select a faster implementation, never changes the
     * result. Default deactivates this behaviour.
     * @return normalized distance as a double between 0.0 and 1.0
     */
    template <typename Sentence2>
    double normalized_distance(const Sentence2& s2, double score_cutoff = 1.0, double score_hint = 1.0) const
    {
        const T& derived = static_cast<const T&>(*this);
        return derived._normalized_distance(make_range(s2), score_cutoff, score_hint);
    }

    /**
     * @brief Overload taking the second sequence as iterator range `[first2, last2)`.
     */
    template <typename InputIt2>
    double normalized_similarity(InputIt2 first2, InputIt2 last2, double score_cutoff = 0.0,
                                 double score_hint = 0.0) const
    {
        return _normalized_similarity(make_range(first2, last2), score_cutoff, score_hint);
    }

    /**
     * @brief Calculates the normalized similarity between the stored sequence and `s2`.
     * @tparam Sentence2 sequence type with begin() and end()
     * @param s2 second sequence
     * @param score_cutoff Score threshold as a float between 0 and 1.0. For a similarity < score_cutoff 0.0
     * is returned instead. Default deactivates this behaviour.
     * @param score_hint Expected result. Only used to select a faster implementation, never changes the
     * result. Default deactivates this behaviour.
     * @return normalized similarity as a double between 0.0 and 1.0
     */
    template <typename Sentence2>
    double normalized_similarity(const Sentence2& s2, double score_cutoff = 0.0,
                                 double score_hint = 0.0) const
    {
        return _normalized_similarity(make_range(s2), score_cutoff, score_hint);
    }

protected:
    template <typename InputIt2>
    double _normalized_distance(const Range<InputIt2>& s2, double score_cutoff, double score_hint) const
    {
        const T& derived = static_cast<const T&>(*this);
        auto maximum = derived.maximum(s2);
        auto cutoff_distance = cutoff_norm_dist_to_dist(maximum, score_cutoff);
        auto hint_distance = cutoff_norm_dist_to_dist(maximum, score_hint);
        double dist = static_cast<double>(derived._distance(s2, cutoff_distance, hint_distance));
        double norm_dist = (maximum != 0) ? dist / static_cast<double>(maximum) : 0.0;
        return (norm_dist <= score_cutoff) ? norm_dist : 1.0;
    }

    template <typename InputIt2>
    double _normalized_similarity(const Range<InputIt2>& s2, double score_cutoff, double score_hint) const
    {
        double cutoff_score = cutoff_norm_sim_to_norm_dist(score_cutoff);
        double hint_score = cutoff_norm_sim_to_norm_dist(score_hint);
        const T& derived = static_cast<const T&>(*this);
        double norm_dist = derived._normalized_distance(s2, cutoff_score, hint_score);
        double norm_sim = 1.0 - norm_dist;
        return (norm_sim >= score_cutoff) ? norm_sim : 0.0;
    }

    CachedNormalizedMetricBase()
    {}
    friend T;
};

template <typename T, typename ResType, int64_t WorstSimilarity, int64_t WorstDistance>
struct CachedDistanceBase : public CachedNormalizedMetricBase<T> {
    /**
     * @brief Overload taking the second sequence as iterator range `[first2, last2)`.
     */
    template <typename InputIt2>
    ResType distance(InputIt2 first2, InputIt2 last2,
                     ResType score_cutoff = static_cast<ResType>(WorstDistance),
                     ResType score_hint = static_cast<ResType>(WorstDistance)) const
    {
        const T& derived = static_cast<const T&>(*this);
        return derived._distance(make_range(first2, last2), score_cutoff, score_hint);
    }

    /**
     * @brief Calculates the distance between the stored sequence and `s2`.
     * @tparam Sentence2 sequence type with begin() and end()
     * @param s2 second sequence
     * @param score_cutoff Maximum distance that is of interest. If the distance is larger, `score_cutoff + 1`
     * is returned instead (1.0 for metrics returning a double). Default deactivates this behaviour.
     * @param score_hint Expected result. Only used to select a faster implementation, never changes the
     * result. Default deactivates this behaviour.
     * @return distance
     */
    template <typename Sentence2>
    ResType distance(const Sentence2& s2, ResType score_cutoff = static_cast<ResType>(WorstDistance),
                     ResType score_hint = static_cast<ResType>(WorstDistance)) const
    {
        const T& derived = static_cast<const T&>(*this);
        return derived._distance(make_range(s2), score_cutoff, score_hint);
    }

    /**
     * @brief Overload taking the second sequence as iterator range `[first2, last2)`.
     */
    template <typename InputIt2>
    ResType similarity(InputIt2 first2, InputIt2 last2,
                       ResType score_cutoff = static_cast<ResType>(WorstSimilarity),
                       ResType score_hint = static_cast<ResType>(WorstSimilarity)) const
    {
        return _similarity(make_range(first2, last2), score_cutoff, score_hint);
    }

    /**
     * @brief Calculates the similarity between the stored sequence and `s2`.
     * @tparam Sentence2 sequence type with begin() and end()
     * @param s2 second sequence
     * @param score_cutoff Minimum similarity that is of interest. If the similarity is lower, 0 is returned
     * instead. Default deactivates this behaviour.
     * @param score_hint Expected result. Only used to select a faster implementation, never changes the
     * result. Default deactivates this behaviour.
     * @return similarity
     */
    template <typename Sentence2>
    ResType similarity(const Sentence2& s2, ResType score_cutoff = static_cast<ResType>(WorstSimilarity),
                       ResType score_hint = static_cast<ResType>(WorstSimilarity)) const
    {
        return _similarity(make_range(s2), score_cutoff, score_hint);
    }

protected:
    template <typename InputIt2>
    ResType _similarity(const Range<InputIt2>& s2, ResType score_cutoff, ResType score_hint) const
    {
        const T& derived = static_cast<const T&>(*this);
        ResType maximum = derived.maximum(s2);
        if (score_cutoff > maximum) return 0;

        score_hint = std::min(score_cutoff, score_hint);
        ResType cutoff_distance = maximum - score_cutoff;
        ResType hint_distance = maximum - score_hint;
        ResType dist = derived._distance(s2, cutoff_distance, hint_distance);
        ResType sim = maximum - dist;
        return (sim >= score_cutoff) ? sim : 0;
    }

    CachedDistanceBase()
    {}
    friend T;
};

template <typename T, typename ResType, int64_t WorstSimilarity, int64_t WorstDistance>
struct CachedSimilarityBase : public CachedNormalizedMetricBase<T> {
    /**
     * @brief Overload taking the second sequence as iterator range `[first2, last2)`.
     */
    template <typename InputIt2>
    ResType distance(InputIt2 first2, InputIt2 last2,
                     ResType score_cutoff = static_cast<ResType>(WorstDistance),
                     ResType score_hint = static_cast<ResType>(WorstDistance)) const
    {
        return _distance(make_range(first2, last2), score_cutoff, score_hint);
    }

    /**
     * @brief Calculates the distance between the stored sequence and `s2`.
     * @tparam Sentence2 sequence type with begin() and end()
     * @param s2 second sequence
     * @param score_cutoff Maximum distance that is of interest. If the distance is larger, `score_cutoff + 1`
     * is returned instead (1.0 for metrics returning a double). Default deactivates this behaviour.
     * @param score_hint Expected result. Only used to select a faster implementation, never changes the
     * result. Default deactivates this behaviour.
     * @return distance
     */
    template <typename Sentence2>
    ResType distance(const Sentence2& s2, ResType score_cutoff = static_cast<ResType>(WorstDistance),
                     ResType score_hint = static_cast<ResType>(WorstDistance)) const
    {
        return _distance(make_range(s2), score_cutoff, score_hint);
    }

    /**
     * @brief Overload taking the second sequence as iterator range `[first2, last2)`.
     */
    template <typename InputIt2>
    ResType similarity(InputIt2 first2, InputIt2 last2,
                       ResType score_cutoff = static_cast<ResType>(WorstSimilarity),
                       ResType score_hint = static_cast<ResType>(WorstSimilarity)) const
    {
        const T& derived = static_cast<const T&>(*this);
        return derived._similarity(make_range(first2, last2), score_cutoff, score_hint);
    }

    /**
     * @brief Calculates the similarity between the stored sequence and `s2`.
     * @tparam Sentence2 sequence type with begin() and end()
     * @param s2 second sequence
     * @param score_cutoff Minimum similarity that is of interest. If the similarity is lower, 0 is returned
     * instead. Default deactivates this behaviour.
     * @param score_hint Expected result. Only used to select a faster implementation, never changes the
     * result. Default deactivates this behaviour.
     * @return similarity
     */
    template <typename Sentence2>
    ResType similarity(const Sentence2& s2, ResType score_cutoff = static_cast<ResType>(WorstSimilarity),
                       ResType score_hint = static_cast<ResType>(WorstSimilarity)) const
    {
        const T& derived = static_cast<const T&>(*this);
        return derived._similarity(make_range(s2), score_cutoff, score_hint);
    }

protected:
    template <typename InputIt2>
    ResType _distance(const Range<InputIt2>& s2, ResType score_cutoff, ResType score_hint) const
    {
        const T& derived = static_cast<const T&>(*this);
        ResType maximum = derived.maximum(s2);
        ResType cutoff_similarity =
            (maximum > score_cutoff) ? cutoff_dist_to_sim<ResType>(maximum, score_cutoff) : 0;
        ResType hint_similarity =
            (maximum > score_hint) ? cutoff_dist_to_sim<ResType>(maximum, score_hint) : 0;
        ResType sim = derived._similarity(s2, cutoff_similarity, hint_similarity);
        ResType dist = maximum - sim;
        return _apply_distance_score_cutoff(dist, score_cutoff);
    }

    template <typename U>
    static rapidfuzz::rf_enable_if_t<std::is_floating_point<U>::value, U>
    _apply_distance_score_cutoff(U score, U score_cutoff)
    {
        return (score <= score_cutoff) ? score : 1.0;
    }

    template <typename U>
    static rapidfuzz::rf_enable_if_t<!std::is_floating_point<U>::value, U>
    _apply_distance_score_cutoff(U score, U score_cutoff)
    {
        return (score <= score_cutoff) ? score : score_cutoff + 1;
    }

    CachedSimilarityBase()
    {}
    friend T;
};

template <typename T, typename ResType>
struct MultiNormalizedMetricBase {
    template <typename InputIt2>
    void normalized_distance(double* scores, size_t score_count, InputIt2 first2, InputIt2 last2,
                             double score_cutoff = 1.0) const
    {
        _normalized_distance(scores, score_count, make_range(first2, last2), score_cutoff);
    }

    template <typename Sentence2>
    void normalized_distance(double* scores, size_t score_count, const Sentence2& s2,
                             double score_cutoff = 1.0) const
    {
        _normalized_distance(scores, score_count, make_range(s2), score_cutoff);
    }

    template <typename InputIt2>
    void normalized_similarity(double* scores, size_t score_count, InputIt2 first2, InputIt2 last2,
                               double score_cutoff = 0.0) const
    {
        _normalized_similarity(scores, score_count, make_range(first2, last2), score_cutoff);
    }

    template <typename Sentence2>
    void normalized_similarity(double* scores, size_t score_count, const Sentence2& s2,
                               double score_cutoff = 0.0) const
    {
        _normalized_similarity(scores, score_count, make_range(s2), score_cutoff);
    }

protected:
    /* shortest and longest inserted string, recorded by the scorers in insert */
    size_t min_len = std::numeric_limits<size_t>::max();
    size_t max_len = 0;

    void track_len(size_t len)
    {
        min_len = std::min(min_len, len);
        max_len = std::max(max_len, len);
    }

    template <typename Convert, typename Keep>
    bool length_skip(size_t len2, Convert convert, Keep keep) const
    {
        if (min_len > max_len) return false;
        const T& derived = static_cast<const T&>(*this);
        size_t len1 = std::min(std::max(len2, min_len), max_len);
        return !keep(convert(derived.length_best_score(len1, len2), derived.length_maximum(len1, len2)));
    }

    template <typename U>
    void fill_scores(U* scores, U value) const
    {
        const T& derived = static_cast<const T&>(*this);
        std::fill(scores, scores + derived.result_count(), value);
    }

    template <typename InputIt2, typename U, typename Convert, typename Keep>
    void _converted_scores(U* scores, size_t score_count, const Range<InputIt2>& s2, ResType dist_cutoff,
                           Convert convert, Keep keep, U fill) const
    {
        const T& derived = static_cast<const T&>(*this);
        if (score_count < derived.result_count())
            throw std::invalid_argument("scores has to have >= result_count() elements");

        if (length_skip(s2.size(), convert, keep)) {
            fill_scores(scores, fill);
            return;
        }

        // reinterpretation only works when the types have the same size
        ResType* native = nullptr;

        RAPIDFUZZ_IF_CONSTEXPR (sizeof(U) == sizeof(ResType))
            native = reinterpret_cast<ResType*>(scores);
        else
            native = new ResType[derived.result_count()];

        derived._native_scores(native, s2, dist_cutoff);

        for (size_t i = 0; i < derived.get_input_count(); ++i) {
            U score = convert(native[i], derived.maximum(i, s2));
            scores[i] = keep(score) ? score : fill;
        }

        RAPIDFUZZ_IF_CONSTEXPR (sizeof(U) != sizeof(ResType)) delete[] native;
    }

    static double norm_distance(ResType dist, ResType maximum)
    {
        return (maximum != 0) ? static_cast<double>(dist) / static_cast<double>(maximum) : 0.0;
    }

    /* the maximum is monotonic in the length, so the longest string gives the largest distance cutoff */
    template <typename InputIt2>
    ResType longest_maximum(const Range<InputIt2>& s2) const
    {
        const T& derived = static_cast<const T&>(*this);
        return derived.length_maximum(max_len, s2.size());
    }

    template <typename InputIt2>
    void _normalized_distance(double* scores, size_t score_count, const Range<InputIt2>& s2,
                              double score_cutoff = 1.0) const
    {
        _converted_scores(
            scores, score_count, s2, cutoff_norm_dist_to_dist<ResType>(longest_maximum(s2), score_cutoff),
            [](ResType native, ResType maximum) {
                return norm_distance(T::to_distance(native, maximum), maximum);
            },
            [score_cutoff](double norm_dist) { return norm_dist <= score_cutoff; }, 1.0);
    }

    template <typename InputIt2>
    void _normalized_similarity(double* scores, size_t score_count, const Range<InputIt2>& s2,
                                double score_cutoff) const
    {
        _converted_scores(
            scores, score_count, s2,
            cutoff_norm_dist_to_dist<ResType>(longest_maximum(s2),
                                              cutoff_norm_sim_to_norm_dist(score_cutoff)),
            [](ResType native, ResType maximum) {
                return 1.0 - norm_distance(T::to_distance(native, maximum), maximum);
            },
            [score_cutoff](double norm_sim) { return norm_sim >= score_cutoff; }, 0.0);
    }

    template <typename U = ResType>
    static rapidfuzz::rf_enable_if_t<std::is_floating_point<U>::value, U> distance_fill(U)
    {
        return 1.0;
    }

    template <typename U = ResType>
    static rapidfuzz::rf_enable_if_t<!std::is_floating_point<U>::value, U> distance_fill(U score_cutoff)
    {
        return score_cutoff + 1;
    }

    MultiNormalizedMetricBase()
    {}
    friend T;
};

template <typename T, typename ResType, int64_t WorstSimilarity, int64_t WorstDistance>
struct MultiDistanceBase : public MultiNormalizedMetricBase<T, ResType> {
    template <typename InputIt2>
    void distance(ResType* scores, size_t score_count, InputIt2 first2, InputIt2 last2,
                  ResType score_cutoff = static_cast<ResType>(WorstDistance)) const
    {
        _checked_distance(scores, score_count, make_range(first2, last2), score_cutoff);
    }

    template <typename Sentence2>
    void distance(ResType* scores, size_t score_count, const Sentence2& s2,
                  ResType score_cutoff = static_cast<ResType>(WorstDistance)) const
    {
        _checked_distance(scores, score_count, make_range(s2), score_cutoff);
    }

    template <typename InputIt2>
    void similarity(ResType* scores, size_t score_count, InputIt2 first2, InputIt2 last2,
                    ResType score_cutoff = static_cast<ResType>(WorstSimilarity)) const
    {
        _similarity(scores, score_count, make_range(first2, last2), score_cutoff);
    }

    template <typename Sentence2>
    void similarity(ResType* scores, size_t score_count, const Sentence2& s2,
                    ResType score_cutoff = static_cast<ResType>(WorstSimilarity)) const
    {
        _similarity(scores, score_count, make_range(s2), score_cutoff);
    }

protected:
    static ResType to_distance(ResType dist, ResType)
    {
        return dist;
    }

    template <typename InputIt2>
    void _native_scores(ResType* scores, const Range<InputIt2>& s2, ResType dist_cutoff) const
    {
        const T& derived = static_cast<const T&>(*this);
        derived._distance(scores, derived.result_count(), s2, dist_cutoff);
    }

    template <typename InputIt2>
    void _checked_distance(ResType* scores, size_t score_count, const Range<InputIt2>& s2,
                           ResType score_cutoff) const
    {
        const T& derived = static_cast<const T&>(*this);
        if (score_count < derived.result_count())
            throw std::invalid_argument("scores has to have >= result_count() elements");

        if (this->length_skip(
                s2.size(), [](ResType dist, ResType) { return dist; },
                [score_cutoff](ResType dist) { return dist <= score_cutoff; }))
        {
            this->fill_scores(scores, this->distance_fill(score_cutoff));
            return;
        }

        derived._distance(scores, score_count, s2, score_cutoff);
    }

    template <typename InputIt2>
    void _similarity(ResType* scores, size_t score_count, const Range<InputIt2>& s2,
                     ResType score_cutoff) const
    {
        ResType maximum = static_cast<const T&>(*this).length_maximum(this->max_len, s2.size());
        ResType dist_cutoff = (maximum > score_cutoff) ? maximum - score_cutoff : 0;

        this->_converted_scores(
            scores, score_count, s2, dist_cutoff,
            [](ResType dist, ResType max_dist) { return (dist <= max_dist) ? max_dist - dist : 0; },
            [score_cutoff](ResType sim) { return sim >= score_cutoff; }, ResType(0));
    }

    MultiDistanceBase()
    {}
    friend T;
};

template <typename T, typename ResType, int64_t WorstSimilarity, int64_t WorstDistance>
struct MultiSimilarityBase : public MultiNormalizedMetricBase<T, ResType> {
    template <typename InputIt2>
    void distance(ResType* scores, size_t score_count, InputIt2 first2, InputIt2 last2,
                  ResType score_cutoff = static_cast<ResType>(WorstDistance)) const
    {
        _distance(scores, score_count, make_range(first2, last2), score_cutoff);
    }

    template <typename Sentence2>
    void distance(ResType* scores, size_t score_count, const Sentence2& s2,
                  ResType score_cutoff = static_cast<ResType>(WorstDistance)) const
    {
        _distance(scores, score_count, make_range(s2), score_cutoff);
    }

    template <typename InputIt2>
    void similarity(ResType* scores, size_t score_count, InputIt2 first2, InputIt2 last2,
                    ResType score_cutoff = static_cast<ResType>(WorstSimilarity)) const
    {
        _checked_similarity(scores, score_count, make_range(first2, last2), score_cutoff);
    }

    template <typename Sentence2>
    void similarity(ResType* scores, size_t score_count, const Sentence2& s2,
                    ResType score_cutoff = static_cast<ResType>(WorstSimilarity)) const
    {
        _checked_similarity(scores, score_count, make_range(s2), score_cutoff);
    }

protected:
    static ResType to_distance(ResType sim, ResType maximum)
    {
        return maximum - sim;
    }

    template <typename InputIt2>
    void _native_scores(ResType* scores, const Range<InputIt2>& s2, ResType dist_cutoff) const
    {
        const T& derived = static_cast<const T&>(*this);
        ResType maximum = derived.length_maximum(this->min_len, s2.size());
        ResType sim_cutoff = (maximum > dist_cutoff) ? cutoff_dist_to_sim<ResType>(maximum, dist_cutoff) : 0;
        derived._similarity(scores, derived.result_count(), s2, sim_cutoff);
    }

    template <typename InputIt2>
    void _checked_similarity(ResType* scores, size_t score_count, const Range<InputIt2>& s2,
                             ResType score_cutoff) const
    {
        const T& derived = static_cast<const T&>(*this);
        if (score_count < derived.result_count())
            throw std::invalid_argument("scores has to have >= result_count() elements");

        if (this->length_skip(
                s2.size(), [](ResType sim, ResType) { return sim; },
                [score_cutoff](ResType sim) { return sim >= score_cutoff; }))
        {
            this->fill_scores(scores, ResType(0));
            return;
        }

        derived._similarity(scores, score_count, s2, score_cutoff);
    }

    template <typename InputIt2>
    void _distance(ResType* scores, size_t score_count, const Range<InputIt2>& s2, ResType score_cutoff) const
    {
        this->_converted_scores(
            scores, score_count, s2, score_cutoff, &MultiSimilarityBase::to_distance,
            [score_cutoff](ResType dist) { return dist <= score_cutoff; }, this->distance_fill(score_cutoff));
    }

    MultiSimilarityBase()
    {}
    friend T;
};

} // namespace detail
} // namespace rapidfuzz

#include <cassert>
#include <cstddef>
#include <limits>
#include <numeric>

namespace rapidfuzz {
namespace detail {

template <typename IntType>
struct RowId {
    IntType val = -1;
    friend bool operator==(const RowId& lhs, const RowId& rhs)
    {
        return lhs.val == rhs.val;
    }

    friend bool operator!=(const RowId& lhs, const RowId& rhs)
    {
        return !(lhs == rhs);
    }
};

/*
 * Bit-parallel implementation of the unrestricted Damerau-Levenshtein distance for len1 <= 64.
 *
 * It extends the algorithm of Hyyroe (2003), which calculates the OSA distance, with a transposition
 * that can be preceded by deletions or followed by insertions. Based on
 * "An O(N) bit-parallel algorithm for the unrestricted Damerau-Levenshtein distance"
 * from Heikki Vesalainen (2026, https://doi.org/10.5281/zenodo.19255200).
 * Besides VP / VN it keeps two additional bit vectors:
 *  - TXI: rows, where a transposition can be completed by a later match (transposition before inserts)
 *  - TX:  rows, where a transposition ends in the current column
 * Transpositions with deletions in between are found by carrying a bit through VP using an addition.
 * Variable names follow the paper, where PM_old is eq_1.
 */
template <typename PM_Vec, typename InputIt2>
size_t damerau_levenshtein_bitparallel_word(const PM_Vec& PM, size_t len1, const Range<InputIt2>& s2)
{
    assert(len1 != 0 && len1 <= 64);

    uint64_t VP = ~UINT64_C(0);
    uint64_t VN = 0;
    uint64_t PM_old = 0;
    uint64_t TX = 0;
    uint64_t TXI = 0;
    size_t dist = len1;

    const uint64_t mask = UINT64_C(1) << (len1 - 1);

    for (const auto& ch : s2) {
        uint64_t PM_j = PM.get(0, ch);

        uint64_t TXD = PM_old & ((((PM_j & ~TX) << 1) + (VP & ~(PM_old | PM_j))));
        TX = TXD | ((TXI & PM_j) << 1);
        uint64_t D0 = (((PM_j & VP) + VP) ^ VP) | PM_j | VN | TX;
        uint64_t HP = VN | ~(D0 | VP);
        uint64_t HN = VP & D0;
        TXI = ((PM_j >> 1) & ~TX) | (TXI & HP);

        dist += bool(HP & mask);
        dist -= bool(HN & mask);

        HP = (HP << 1) | 1;
        HN = (HN << 1);
        VP = HN | ~(D0 | HP);
        VN = HP & D0;
        PM_old = PM_j;
    }

    return dist;
}

#ifdef RAPIDFUZZ_SIMD
/*
 * Bit-parallel Damerau-Levenshtein distance (see damerau_levenshtein_bitparallel_word) for
 * native_simd<VecType>::size strings in parallel. Every lane contains the bit vectors of a different first
 * string (<= bit width of VecType characters), all lanes are compared to the same string s2.
 */
template <typename VecType, typename InputIt, int _lto_hack = RAPIDFUZZ_LTO_HACK>
void damerau_levenshtein_bitparallel_simd(MutableRange<size_t> scores, const BlockPatternMatchVector& block,
                                          const VecType* s1_lengths, const VecType* s1_masks,
                                          const Range<InputIt>& s2, size_t score_cutoff) noexcept
{
#    ifdef RAPIDFUZZ_AVX2
    using namespace simd_avx2;
#    elif defined(RAPIDFUZZ_NEON)
    using namespace simd_neon;
#    else
    using namespace simd_sse2;
#    endif
    static constexpr size_t alignment = native_simd<VecType>::alignment;
    static constexpr size_t vec_width = native_simd<VecType>::size;
    static constexpr size_t vecs = native_simd<uint64_t>::size;
    assert(block.size() % vecs == 0);

    native_simd<VecType> zero(VecType(0));
    native_simd<VecType> one(1);
    size_t result_index = 0;

    for (size_t cur_vec = 0; cur_vec < block.size(); cur_vec += vecs) {
        /* VP is set to 1^m */
        native_simd<VecType> VP(static_cast<VecType>(-1));
        native_simd<VecType> VN(VecType(0));
        native_simd<VecType> PM_j_old(VecType(0));
        native_simd<VecType> TX(VecType(0));
        native_simd<VecType> TXI(VecType(0));

        native_simd<VecType> currDist(s1_lengths + result_index);
        /* mask used when computing D[m,j] in the paper 10^(m-1) */
        native_simd<VecType> mask(s1_masks + result_index);

        for (const auto& ch : s2) {
            native_simd<VecType> PM_j(block.get_row(cur_vec, ch));

            /* transposition with deletions in between (carried through VP by the addition) and
             * transposition with insertions in between (kept in TXI) */
            auto TXD = PM_j_old & (((andnot(PM_j, TX)) << 1) + andnot(VP, PM_j_old | PM_j));
            TX = TXD | ((TXI & PM_j) << 1);

            auto D0 = (((PM_j & VP) + VP) ^ VP) | PM_j | VN | TX;
            auto HP = VN | ~(D0 | VP);
            auto HN = VP & D0;
            TXI = andnot(PM_j >> 1, TX) | (TXI & HP);

            currDist += andnot(one, (HP & mask) == zero);
            currDist -= andnot(one, (HN & mask) == zero);

            HP = (HP << 1) | one;
            HN = (HN << 1);

            VP = HN | ~(D0 | HP);
            VN = HP & D0;
            PM_j_old = PM_j;
        }

        alignas(alignment) std::array<VecType, vec_width> distances;
        currDist.store(distances.data());

        /* the counters store the distance modulo 2^bits. It lies in [min_dist, min_dist + len1] and len1
         * always fits into VecType, so it can be restored from min_dist. Empty strings are not handled by the
         * counters */
        for (size_t i = 0; i < vec_width; ++i) {
            size_t len1 = static_cast<size_t>(s1_lengths[result_index]);
            size_t min_dist = abs_diff(len1, s2.size());
            size_t score = len1 ? min_dist + static_cast<size_t>(static_cast<VecType>(
                                                 distances[i] - static_cast<VecType>(min_dist)))
                                : s2.size();
            scores[result_index] = (score <= score_cutoff) ? score : score_cutoff + 1;
            result_index++;
        }
    }
}

/*
 * Blockwise Damerau-Levenshtein distance (see damerau_levenshtein_bitparallel_block) of a group of
 * native_simd<uint64_t>::size strings (one per lane) against s2. See MultiLongPatternStorage for the layout
 * of the bit vectors.
 *
 * The band only depends on the diagonals, so all lanes process the same blocks in every column. It is the
 * union of the bands of all lanes. Instead of tracking the score of the last row of every lane, the distance
 * is calculated from the vertical deltas in the final column: D[m][n] = D[0][n] + sum(VP) - sum(VN).
 *
 * @param dists   result array with `lanes` elements. Receives the distance for every lane, or max + 1 when
 *                it exceeds max
 */
template <typename InputIt2>
void damerau_levenshtein_simd_blockwise(size_t* dists, const BlockPatternMatchVector& PM, size_t word_offset,
                                        size_t words, const size_t* lens1, const Range<InputIt2>& s2,
                                        size_t max)
{
#    ifdef RAPIDFUZZ_AVX2
    using namespace simd_avx2;
#    elif defined(RAPIDFUZZ_NEON)
    using namespace simd_neon;
#    else
    using namespace simd_sse2;
#    endif
    static constexpr size_t lanes = native_simd<uint64_t>::size;
    static constexpr ptrdiff_t word_size = 64;
    static constexpr bool extended_ascii_only =
        BlockPatternMatchVector::extended_ascii_only<iter_value_t<InputIt2>>();

    const size_t len2 = s2.size();
    const ptrdiff_t n = static_cast<ptrdiff_t>(len2);

    /* union of the diagonals [lo, hi] (column - row) of all lanes, which can be part of a path with at most
     * max edits. Widened by one diagonal like in damerau_levenshtein_bitparallel_block. */
    ptrdiff_t band_lo = 0;
    ptrdiff_t band_hi = 0;
    bool any_active = false;
    bool active[lanes];

    for (size_t j = 0; j < lanes; ++j) {
        size_t m = lens1[j];
        active[j] = false;
        if (m == 0) {
            dists[j] = (len2 <= max) ? len2 : max + 1;
            continue;
        }

        dists[j] = max + 1;
        size_t k = std::min(max, std::max(m, len2));
        if (abs_diff(m, len2) > k) continue;

        active[j] = true;
        ptrdiff_t delta = n - static_cast<ptrdiff_t>(m);
        ptrdiff_t half = static_cast<ptrdiff_t>((k - abs_diff(m, len2)) / 2);
        ptrdiff_t lo = std::min<ptrdiff_t>(0, delta) - half - 1;
        ptrdiff_t hi = std::max<ptrdiff_t>(0, delta) + half + 1;
        band_lo = any_active ? std::min(band_lo, lo) : lo;
        band_hi = any_active ? std::max(band_hi, hi) : hi;
        any_active = true;
    }

    if (!any_active) return;

    /* blocks which are not part of the band yet are still in their initial state */
    std::vector<uint64_t> VP(words * lanes, ~UINT64_C(0));
    std::vector<uint64_t> VN(words * lanes, 0);
    std::vector<uint64_t> PMs(words * lanes, 0);
    std::vector<uint64_t> TXs(words * lanes, 0);
    std::vector<uint64_t> TXIs(words * lanes, 0);

    /* T is the score D[64 * first_block][column] of the row above the first block of the band */
    std::array<uint64_t, lanes> T;
    T.fill(0);
    size_t first_block = 0;

    const native_simd<uint64_t> zero(static_cast<uint64_t>(0));
    const native_simd<uint64_t> one(static_cast<uint64_t>(1));

    /* carry of a + b = sum (bitwise, no unsigned 64 bit compare required) */
    auto carry_of = [](const native_simd<uint64_t>& a, const native_simd<uint64_t>& b,
                       const native_simd<uint64_t>& sum) { return ((a & b) | andnot(a | b, sum)) >> 63; };

    auto iter_s2 = s2.begin();
    for (ptrdiff_t col = 1; col <= n; ++col, ++iter_s2) {
        /* band in bit indices (row - 1) */
        ptrdiff_t first_bit = col - band_hi - 1;
        ptrdiff_t last_bit = col - band_lo - 1;
        size_t new_first = first_bit > 0 ? static_cast<size_t>(first_bit / word_size) : 0;
        size_t last_block = std::min(words - 1, static_cast<size_t>(last_bit / word_size));

        /* the band left the matrix, so the distance is larger than max for all lanes */
        if (new_first >= words) return;

        /* the blocks above the band do not change anymore. Move their score into T */
        for (; first_block < new_first; ++first_block) {
            auto vp = popcount(native_simd<uint64_t>(&VP[first_block * lanes]));
            auto vn = popcount(native_simd<uint64_t>(&VN[first_block * lanes]));
            for (size_t j = 0; j < lanes; ++j)
                T[j] += static_cast<uint64_t>(vp[j]) - static_cast<uint64_t>(vn[j]);
        }
        for (size_t j = 0; j < lanes; ++j)
            T[j] += 1;

        native_simd<uint64_t> HP_carry = one;
        native_simd<uint64_t> HN_carry(zero);
        native_simd<uint64_t> add_carry(zero);
        native_simd<uint64_t> shift_carry_pm(zero);
        native_simd<uint64_t> shift_carry_txi(zero);

        const uint64_t* PM_row = nullptr;
        RAPIDFUZZ_IF_CONSTEXPR (extended_ascii_only) PM_row = PM.get_row(word_offset, *iter_s2);
        auto get_PM_block = [&](size_t block) {
            return extended_ascii_only ? PM_row + block * lanes
                                       : PM.get_row(word_offset + block * lanes, *iter_s2);
        };

        native_simd<uint64_t> PM_j(get_PM_block(first_block));
        for (size_t block = first_block; block <= last_block; ++block) {
            /* the top bit of TXI depends on the next block */
            native_simd<uint64_t> PM_next(zero);
            if (block + 1 < words) PM_next = native_simd<uint64_t>(get_PM_block(block + 1));

            native_simd<uint64_t> VP_b(&VP[block * lanes]);
            native_simd<uint64_t> VN_b(&VN[block * lanes]);
            native_simd<uint64_t> PM_old(&PMs[block * lanes]);
            native_simd<uint64_t> TX_old(&TXs[block * lanes]);
            native_simd<uint64_t> TXI_old(&TXIs[block * lanes]);

            /* transposition with deletions in between: carry of an addition through VP */
            native_simd<uint64_t> pm_tx = andnot(PM_j, TX_old);
            native_simd<uint64_t> pm_shifted = (pm_tx << 1) | shift_carry_pm;
            shift_carry_pm = pm_tx >> 63;
            native_simd<uint64_t> add_b = andnot(VP_b, PM_old | PM_j);
            native_simd<uint64_t> sum1 = pm_shifted + add_b;
            native_simd<uint64_t> sum2 = sum1 + add_carry;
            add_carry = carry_of(pm_shifted, add_b, sum1) | carry_of(sum1, add_carry, sum2);
            native_simd<uint64_t> TXD = PM_old & sum2;

            /* transposition with insertions in between */
            native_simd<uint64_t> txi_pm = TXI_old & PM_j;
            native_simd<uint64_t> txi_shifted = (txi_pm << 1) | shift_carry_txi;
            shift_carry_txi = txi_pm >> 63;
            native_simd<uint64_t> TX = TXD | txi_shifted;

            native_simd<uint64_t> X = PM_j | HN_carry | TX;
            native_simd<uint64_t> D0 = (((X & VP_b) + VP_b) ^ VP_b) | X | VN_b;
            native_simd<uint64_t> HP = VN_b | ~(D0 | VP_b);
            native_simd<uint64_t> HN = D0 & VP_b;

            (andnot((PM_j >> 1) | (PM_next << 63), TX) | (TXI_old & HP)).storeu(&TXIs[block * lanes]);
            TX.storeu(&TXs[block * lanes]);
            PM_j.storeu(&PMs[block * lanes]);

            native_simd<uint64_t> HP_carry_next = HP >> 63;
            native_simd<uint64_t> HN_carry_next = HN >> 63;
            HP = (HP << 1) | HP_carry;
            HN = (HN << 1) | HN_carry;
            HP_carry = HP_carry_next;
            HN_carry = HN_carry_next;

            (HN | ~(D0 | HP)).storeu(&VP[block * lanes]);
            (HP & D0).storeu(&VN[block * lanes]);

            PM_j = PM_next;
        }
    }

    for (size_t j = 0; j < lanes; ++j) {
        size_t m = lens1[j];
        if (!active[j]) continue;

        uint64_t dist = T[j];
        for (size_t block = first_block; block < words; ++block) {
            size_t bits = (m > block * 64) ? std::min<size_t>(64, m - block * 64) : 0;
            if (bits == 0) break;
            uint64_t mask = (bits == 64) ? ~UINT64_C(0) : ((UINT64_C(1) << bits) - 1);
            dist += popcount(VP[block * lanes + j] & mask);
            dist -= popcount(VN[block * lanes + j] & mask);
        }
        dists[j] = (dist <= max) ? static_cast<size_t>(dist) : max + 1;
    }
}
#endif

/*
 * Blockwise version of damerau_levenshtein_bitparallel_word for longer strings.
 *
 * Blocks of one column are processed from the lowest to the highest row. Besides the horizontal delta
 * (as in the blockwise algorithm of Myers) the following is passed on to the next block:
 *  - the carry of the addition that finds the end of a transposition with deletions in between
 *    (it can travel through any number of blocks)
 *  - the bits shifted out of (PM_j & ~TX) << 1 and (TXI & PM_j) << 1
 * The horizontal delta only modifies the match vector used for D0, the transposition vectors always use
 * the real match vector.
 *
 * Only blocks containing a cell of a diagonal band are calculated. Cells outside of it can not be part of an
 * alignment with cost <= max, so ignoring them (carries, transposition candidates, vertical deltas) only
 * increases cells outside of the band. A block entering the band starts with vertical delta +1 in every row
 * and no transposition candidates. This is no valid matrix column, so the transposition vector is treated
 * like a match when propagating zero diagonal deltas (see PM_m).
 *
 * Returns the distance, or a value > max if the distance is larger than max.
 */
template <typename InputIt2>
size_t damerau_levenshtein_bitparallel_block(const BlockPatternMatchVector& PM, size_t len1,
                                             const Range<InputIt2>& s2,
                                             size_t max = std::numeric_limits<size_t>::max())
{
    assert(len1 != 0);

    struct Row {
        uint64_t VP;
        uint64_t VN;
        uint64_t PM_old;
        uint64_t TX;
        uint64_t TXI;

        Row() : VP(~UINT64_C(0)), VN(0), PM_old(0), TX(0), TXI(0)
        {}
    };

    static constexpr bool extended_ascii_only =
        BlockPatternMatchVector::extended_ascii_only<iter_value_t<InputIt2>>();

    const size_t len2 = s2.size();
    if (max < abs_diff(len1, len2)) return max + 1;

    const size_t word_size = 64;
    const size_t words = PM.size();
    const unsigned last_shift = static_cast<unsigned>((len1 - 1) % word_size);

    /* diagonal band (cell (i, j), 1-based, is on diagonal j - i), widened by one diagonal since transposition
     * candidates lie one diagonal further out */
    const ptrdiff_t delta = static_cast<ptrdiff_t>(len2) - static_cast<ptrdiff_t>(len1);
    const ptrdiff_t abs_delta = delta < 0 ? -delta : delta;
    const ptrdiff_t band_max = static_cast<ptrdiff_t>(std::min(max, std::max(len1, len2)));
    const ptrdiff_t slack = (band_max - abs_delta) / 2;
    const ptrdiff_t diag_lo = std::min<ptrdiff_t>(0, delta) - slack - 1;
    const ptrdiff_t diag_hi = std::max<ptrdiff_t>(0, delta) + slack + 1;

    /* first / last block containing a cell of the band in column j (1-based) */
    auto band_first_block = [&](ptrdiff_t j) {
        ptrdiff_t row = std::max<ptrdiff_t>(1, j - diag_hi);
        return static_cast<size_t>(row - 1) / word_size;
    };
    auto band_last_block = [&](ptrdiff_t j) {
        ptrdiff_t row = std::min<ptrdiff_t>(static_cast<ptrdiff_t>(len1), j - diag_lo);
        return static_cast<size_t>(row - 1) / word_size;
    };

    std::vector<Row> vecs(words);
    /* score in the last row of each block */
    std::vector<size_t> scores(words);
    for (size_t i = 0; i + 1 < words; ++i)
        scores[i] = (i + 1) * word_size;
    scores[words - 1] = len1;

    size_t first_block = 0;
    size_t last_block = band_last_block(1);

    size_t col = 0;
    for (const auto& ch : s2) {
        /* blocks entering the band start with vertical delta +1 */
        {
            const size_t target = band_last_block(static_cast<ptrdiff_t>(col) + 1);
            while (last_block < target) {
                ++last_block;
                vecs[last_block] = Row();
                size_t chars_in_block = (last_block + 1 == words) ? ((len1 - 1) % word_size + 1) : word_size;
                scores[last_block] = scores[last_block - 1] + chars_in_block;
            }
            first_block = band_first_block(static_cast<ptrdiff_t>(col) + 1);
        }

        uint64_t HP_carry = 1;
        uint64_t HN_carry = 0;
        uint64_t add_carry = 0;
        uint64_t shift_carry_pm = 0;
        uint64_t shift_carry_txi = 0;

        auto advance_block = [&](size_t word, uint64_t PM_j, uint64_t PM_next) {
            Row& r = vecs[word];
            const unsigned out_shift = (word + 1 == words) ? last_shift : 63;

            const uint64_t pm_tx = PM_j & ~r.TX;
            const uint64_t pm_shifted = (pm_tx << 1) | shift_carry_pm;
            shift_carry_pm = pm_tx >> 63;
            uint64_t TXD = r.PM_old & addc64(pm_shifted, r.VP & ~(r.PM_old | PM_j), add_carry, &add_carry);

            const uint64_t txi_pm = r.TXI & PM_j;
            const uint64_t txi_shifted = (txi_pm << 1) | shift_carry_txi;
            shift_carry_txi = txi_pm >> 63;
            const uint64_t TX = TXD | txi_shifted;

            /* a negative horizontal delta acts like a match in the lowest row. A transposition acts like a
             * match as well, so its zero diagonal delta is propagated along following +1 vertical deltas
             * (only needed for blocks entering the band late, not in a real column) */
            const uint64_t PM_m = PM_j | HN_carry | TX;
            const uint64_t D0 = (((PM_m & r.VP) + r.VP) ^ r.VP) | PM_m | r.VN;
            uint64_t HP = r.VN | ~(D0 | r.VP);
            uint64_t HN = r.VP & D0;

            r.TXI = ((((PM_j >> 1) | (PM_next << 63))) & ~TX) | (r.TXI & HP);

            const uint64_t HP_out = (HP >> out_shift) & 1;
            const uint64_t HN_out = (HN >> out_shift) & 1;
            scores[word] += static_cast<size_t>(HP_out);
            scores[word] -= static_cast<size_t>(HN_out);

            HP = (HP << 1) | HP_carry;
            HN = (HN << 1) | HN_carry;
            r.VP = HN | ~(D0 | HP);
            r.VN = HP & D0;
            r.PM_old = PM_j;
            r.TX = TX;

            HP_carry = HP_out;
            HN_carry = HN_out;
        };

        /* PM_row[0] is the match vector of the current word. A row covers all words for 1 byte characters and
         * one group of words otherwise, so the lookup is only needed once per group and the vector of the
         * next word is reused in the next iteration. PM_next feeds the top bit of TXI. */
        const uint64_t* PM_row = PM.get_row(first_block, ch);
        uint64_t PM_j = PM_row[0];
        for (size_t word = first_block; word <= last_block; ++word) {
            uint64_t PM_next = 0;
            if (word + 1 < words) {
                if (extended_ascii_only || (word + 1) % BlockPatternMatchVector::group_size != 0)
                    ++PM_row;
                else
                    PM_row = PM.get_row(word + 1, ch);
                PM_next = PM_row[0];
            }
            advance_block(word, PM_j, PM_next);
            PM_j = PM_next;
        }

        ++col;
    }

    if (last_block + 1 != words) return max + 1;

    size_t dist = scores[words - 1];
    return (dist <= max) ? dist : max + 1;
}

template <typename InputIt1, typename InputIt2>
size_t damerau_levenshtein_bitparallel(const Range<InputIt1>& s1, const Range<InputIt2>& s2,
                                       size_t max = std::numeric_limits<size_t>::max())
{
    if (s1.size() <= 64) return damerau_levenshtein_bitparallel_word(PatternMatchVector(s1), s1.size(), s2);

    return damerau_levenshtein_bitparallel_block(BlockPatternMatchVector(s1), s1.size(), s2, max);
}

template <typename InputIt1, typename InputIt2>
size_t damerau_levenshtein_distance(Range<InputIt1> s1, Range<InputIt2> s2, size_t max)
{
    size_t min_edits = abs_diff(s1.size(), s2.size());
    if (min_edits > max) return max + 1;

    /* common affix does not effect Levenshtein distance */
    remove_common_affix(s1, s2);

    if (s1.empty() || s2.empty()) {
        size_t dist = std::max(s1.size(), s2.size());
        return (dist <= max) ? dist : max + 1;
    }

    size_t dist = (s1.size() <= s2.size()) ? damerau_levenshtein_bitparallel(s1, s2, max)
                                           : damerau_levenshtein_bitparallel(s2, s1, max);
    return (dist <= max) ? dist : max + 1;
}

template <typename InputIt1, typename InputIt2>
size_t damerau_levenshtein_distance(const BlockPatternMatchVector& PM, Range<InputIt1> s1, Range<InputIt2> s2,
                                    size_t max)
{
    size_t min_edits = abs_diff(s1.size(), s2.size());
    if (min_edits > max) return max + 1;

    if (s1.empty() || s2.empty()) {
        size_t dist = std::max(s1.size(), s2.size());
        return (dist <= max) ? dist : max + 1;
    }

    const size_t blocks1 = ceil_div(s1.size(), 64);
    const size_t blocks2 = ceil_div(s2.size(), 64);
    if (2 * blocks2 * s1.size() < blocks1 * s2.size()) return damerau_levenshtein_distance(s1, s2, max);

    size_t dist = (s1.size() <= 64) ? damerau_levenshtein_bitparallel_word(PM, s1.size(), s2)
                                    : damerau_levenshtein_bitparallel_block(PM, s1.size(), s2, max);
    return (dist <= max) ? dist : max + 1;
}

/*
 * Optimal alignment based on the paper
 * "Linear space string correction algorithm using the Damerau-Levenshtein distance"
 * (LS_TRACE2) from Chunchun Zhao and Sahni. It is a Hirschberg style divide and conquer, which splits
 * s2 in the middle and needs O(len1) memory. Transpositions crossing the middle are handled separately,
 * since they connect a character before and a character after the split. A crossing transposition has
 * either
 *  - adjacent characters in s2 (so it crosses between s2[mid - 1] and s2[mid]), or
 *  - adjacent characters in s1, the first one aligned to the first occurrence of its character in
 *    s2[mid:], the second one to the last occurrence of its character in s2[:mid]
 * so only the DP values stored for these two cases are required.
 */
struct DLTracePass {
    /* H[i] = DL(s1[:i], s2[:n]), Hprev[i] = DL(s1[:i], s2[:n - 1]) */
    std::vector<int64_t> H;
    std::vector<int64_t> Hprev;
    /* for every s1[j - 1]: FR[j] = DL(s2[:v], s1[:j - 2]) and V[j] = v, where v is the last index in s2
     * with s2[v] == s1[j - 1]. V[j] is -1 when there is none */
    std::vector<int64_t> FR;
    std::vector<int64_t> V;
};

/* s2 has to contain at least one character */
template <typename InputIt1, typename InputIt2>
void damerau_levenshtein_trace_pass(DLTracePass& out, const Range<InputIt1>& s1, const Range<InputIt2>& s2)
{
    const int64_t len1 = static_cast<int64_t>(s1.size());
    const int64_t len2 = static_cast<int64_t>(s2.size());
    const int64_t maxVal = len1 + len2 + 2;
    const size_t size = s1.size() + 2;

    std::vector<int64_t> buffer(3 * size, maxVal);
    int64_t* R2 = buffer.data() + 1;
    int64_t* R1 = R2 + size;
    int64_t* R = R1 + size;
    std::iota(R, R + len1 + 1, int64_t(0));

    std::vector<int64_t> FR_buf(size, maxVal);
    int64_t* FR = FR_buf.data() + 1;
    out.V.assign(s1.size() + 1, -1);
    int64_t* V = out.V.data();

    HybridGrowingHashmap<uint64_t, RowId<int64_t>> last_row_id;

    auto iter_s2 = s2.begin();
    for (int64_t i = 1; i <= len2; i++) {
        int64_t* tmp = R2;
        R2 = R1;
        R1 = R;
        R = tmp;

        R[0] = i;
        int64_t last_col_id = -1;
        int64_t T = maxVal;

        auto iter_s1 = s1.begin();
        for (int64_t j = 1; j <= len1; j++) {
            int64_t temp = std::min({R1[j - 1] + (*iter_s1 != *iter_s2), R[j - 1] + 1, R1[j] + 1});

            if (*iter_s1 == *iter_s2) {
                last_col_id = j;
                FR[j] = R1[j - 2];
                V[j] = i - 1;
                T = R2[j - 1];
            }
            else {
                int64_t k = last_row_id.get(*iter_s1).val;
                int64_t l = last_col_id;

                if ((j - l) == 1)
                    temp = std::min(temp, FR[j] + (i - k));
                else if ((i - k) == 1)
                    temp = std::min(temp, T + (j - l));
            }

            R[j] = std::min(temp, maxVal);
            iter_s1++;
        }
        last_row_id[*iter_s2].val = i;
        iter_s2++;
    }

    out.H.assign(R, R + len1 + 1);
    out.Hprev.assign(R1, R1 + len1 + 1);
    out.FR.assign(FR, FR + len1 + 1);
}

template <typename InputIt1, typename InputIt2>
void damerau_levenshtein_trace(Editops& ops, Range<InputIt1> s1, Range<InputIt2> s2, size_t src_pos,
                               size_t dest_pos)
{
    /* prefix and suffix are no-ops, which do not need to be added to the editops */
    StringAffix affix = remove_common_affix(s1, s2);
    src_pos += affix.prefix_len;
    dest_pos += affix.prefix_len;

    const size_t len1 = s1.size();
    const size_t len2 = s2.size();

    if (len1 == 0) {
        for (size_t q = 0; q < len2; ++q)
            ops.push_back({EditType::Insert, src_pos, dest_pos + q});
        return;
    }
    if (len2 == 0) {
        for (size_t q = 0; q < len1; ++q)
            ops.push_back({EditType::Delete, src_pos + q, dest_pos});
        return;
    }

    /* a transposition requires two characters in both strings, so this is a Levenshtein alignment that
     * keeps the first matching character */
    if (len1 == 1) {
        size_t p = 0;
        while (p < len2 && s2[p] != s1[0])
            ++p;
        bool found = p < len2;
        if (!found) {
            ops.push_back({EditType::Replace, src_pos, dest_pos});
            p = 0;
        }
        for (size_t q = 0; q < len2; ++q) {
            if (q == p) continue;
            ops.push_back({EditType::Insert, (q < p) ? src_pos : src_pos + 1, dest_pos + q});
        }
        return;
    }
    if (len2 == 1) {
        size_t p = 0;
        while (p < len1 && s1[p] != s2[0])
            ++p;
        bool found = p < len1;
        if (!found) {
            ops.push_back({EditType::Replace, src_pos, dest_pos});
            p = 0;
        }
        for (size_t q = 0; q < len1; ++q) {
            if (q == p) continue;
            ops.push_back({EditType::Delete, src_pos + q, (q < p) ? dest_pos : dest_pos + 1});
        }
        return;
    }

    const size_t mid = len2 / 2;
    const int64_t m = static_cast<int64_t>(len1);
    const int64_t n = static_cast<int64_t>(len2);
    const int64_t imid = static_cast<int64_t>(mid);

    DLTracePass fwd;
    DLTracePass bwd;
    damerau_levenshtein_trace_pass(fwd, s1, s2.subseq(0, mid));
    damerau_levenshtein_trace_pass(bwd, s1.reversed(), s2.subseq(mid).reversed());

    /* no crossing transposition: cut s1 at i */
    int64_t best_cost = std::numeric_limits<int64_t>::max();
    int64_t best_i = 0;
    for (int64_t i = 0; i <= m; ++i) {
        int64_t cost = fwd.H[static_cast<size_t>(i)] + bwd.H[static_cast<size_t>(m - i)];
        if (cost < best_cost) {
            best_cost = cost;
            best_i = i;
        }
    }

    /* crossing transposition of s1[u1], s1[u2] with s2[v1], s2[v2] (v2 < mid <= v1) */
    int64_t cc_cost = best_cost;
    int64_t cu1 = 0, cu2 = 0, cv1 = 0, cv2 = 0;
    bool crossing = false;

    /* adjacent in s2: v2 = mid - 1, v1 = mid */
    if (s2[mid - 1] != s2[mid]) {
        int64_t best_prefix = std::numeric_limits<int64_t>::max();
        int64_t best_u1 = 0;
        for (int64_t u2 = 1; u2 < m; ++u2) {
            int64_t u1 = u2 - 1;
            if (s1[static_cast<size_t>(u1)] == s2[mid]) {
                int64_t cand = fwd.Hprev[static_cast<size_t>(u1)] - u1;
                if (cand < best_prefix) {
                    best_prefix = cand;
                    best_u1 = u1;
                }
            }
            if (s1[static_cast<size_t>(u2)] == s2[mid - 1] &&
                best_prefix != std::numeric_limits<int64_t>::max())
            {
                int64_t cost = best_prefix + u2 + bwd.Hprev[static_cast<size_t>(m - (u2 + 1))];
                if (cost < cc_cost) {
                    cc_cost = cost;
                    crossing = true;
                    cu1 = best_u1;
                    cu2 = u2;
                    cv2 = imid - 1;
                    cv1 = imid;
                }
            }
        }
    }

    /* adjacent in s1 */
    for (int64_t u1 = 0; u1 + 1 < m; ++u1) {
        int64_t u2 = u1 + 1;
        if (s1[static_cast<size_t>(u1)] == s1[static_cast<size_t>(u2)]) continue;
        int64_t v2 = fwd.V[static_cast<size_t>(u2 + 1)];
        int64_t vr = bwd.V[static_cast<size_t>(m - u1)];
        if (v2 < 0 || vr < 0) continue;
        int64_t v1 = n - 1 - vr;
        int64_t cost = fwd.FR[static_cast<size_t>(u2 + 1)] + bwd.FR[static_cast<size_t>(m - u1)] + (v1 - v2);
        if (cost < cc_cost) {
            cc_cost = cost;
            crossing = true;
            cu1 = u1;
            cu2 = u2;
            cv1 = v1;
            cv2 = v2;
        }
    }

    if (!crossing) {
        size_t i = static_cast<size_t>(best_i);
        damerau_levenshtein_trace(ops, s1.subseq(0, i), s2.subseq(0, mid), src_pos, dest_pos);
        damerau_levenshtein_trace(ops, s1.subseq(i), s2.subseq(mid), src_pos + i, dest_pos + mid);
        return;
    }

    size_t u1 = static_cast<size_t>(cu1), u2 = static_cast<size_t>(cu2);
    size_t v1 = static_cast<size_t>(cv1), v2 = static_cast<size_t>(cv2);
    damerau_levenshtein_trace(ops, s1.subseq(0, u1), s2.subseq(0, v2), src_pos, dest_pos);

    ops.push_back({EditType::Transpose, src_pos + u1, dest_pos + v2, src_pos + u2, dest_pos + v1});
    /* characters between the transposed ones are deleted / inserted */
    for (size_t q = u1 + 1; q < u2; ++q)
        ops.push_back({EditType::Delete, src_pos + q, dest_pos + v2 + 1});
    for (size_t q = v2 + 1; q < v1; ++q)
        ops.push_back({EditType::Insert, src_pos + u2, dest_pos + q});

    damerau_levenshtein_trace(ops, s1.subseq(u2 + 1), s2.subseq(v1 + 1), src_pos + u2 + 1, dest_pos + v1 + 1);
}

template <typename InputIt1, typename InputIt2>
Editops damerau_levenshtein_editops(const Range<InputIt1>& s1, const Range<InputIt2>& s2)
{
    Editops ops;
    damerau_levenshtein_trace(ops, s1, s2, 0, 0);
    ops.set_src_len(s1.size());
    ops.set_dest_len(s2.size());
    return ops;
}

class DamerauLevenshtein
    : public DistanceBase<DamerauLevenshtein, size_t, 0, std::numeric_limits<int64_t>::max()> {
    friend DistanceBase<DamerauLevenshtein, size_t, 0, std::numeric_limits<int64_t>::max()>;
    friend NormalizedMetricBase<DamerauLevenshtein>;

    template <typename InputIt1, typename InputIt2>
    static size_t maximum(const Range<InputIt1>& s1, const Range<InputIt2>& s2)
    {
        return std::max(s1.size(), s2.size());
    }

    template <typename InputIt1, typename InputIt2>
    static size_t _distance(const Range<InputIt1>& s1, const Range<InputIt2>& s2, size_t score_cutoff, size_t)
    {
        return damerau_levenshtein_distance(s1, s2, score_cutoff);
    }
};

} // namespace detail
} // namespace rapidfuzz
#include <algorithm>

namespace rapidfuzz {

/** @defgroup DamerauLevenshtein DamerauLevenshtein */

/**
 * @brief Overload taking the sequences as iterator ranges `[first1, last1)` and `[first2, last2)`.
 * @ingroup DamerauLevenshtein
 */
template <typename InputIt1, typename InputIt2>
Editops damerau_levenshtein_editops(InputIt1 first1, InputIt1 last1, InputIt2 first2, InputIt2 last2)
{
    return detail::damerau_levenshtein_editops(detail::make_range(first1, last1),
                                               detail::make_range(first2, last2));
}

/**
 * @brief Calculates the edit operations that turn s1 into s2.
 *
 * @ingroup DamerauLevenshtein
 * @tparam Sentence1 sequence type with begin() and end()
 * @tparam Sentence2 sequence type with begin() and end()
 * @param s1 first sequence
 * @param s2 second sequence
 * @return edit operations required to turn s1 into s2
 */
template <typename Sentence1, typename Sentence2>
Editops damerau_levenshtein_editops(const Sentence1& s1, const Sentence2& s2)
{
    return detail::damerau_levenshtein_editops(detail::make_range(s1), detail::make_range(s2));
}

/**
 * @brief Overload taking the sequences as iterator ranges `[first1, last1)` and `[first2, last2)`.
 * @ingroup DamerauLevenshtein
 */
template <typename InputIt1, typename InputIt2>
size_t damerau_levenshtein_distance(InputIt1 first1, InputIt1 last1, InputIt2 first2, InputIt2 last2,
                                    size_t score_cutoff = std::numeric_limits<size_t>::max())
{
    return detail::DamerauLevenshtein::distance(first1, last1, first2, last2, score_cutoff, score_cutoff);
}

/**
 * @brief Calculates the Damerau Levenshtein distance.
 *
 * @ingroup DamerauLevenshtein
 * @tparam Sentence1 sequence type with begin() and end()
 * @tparam Sentence2 sequence type with begin() and end()
 * @param s1 first sequence
 * @param s2 second sequence
 * @param score_cutoff Maximum distance that is of interest. If the distance is larger, `score_cutoff + 1` is
 * returned instead. Default is the maximum value, which deactivates this behaviour.
 * @return distance between s1 and s2
 */
template <typename Sentence1, typename Sentence2>
size_t damerau_levenshtein_distance(const Sentence1& s1, const Sentence2& s2,
                                    size_t score_cutoff = std::numeric_limits<size_t>::max())
{
    return detail::DamerauLevenshtein::distance(s1, s2, score_cutoff, score_cutoff);
}

/**
 * @brief Overload taking the sequences as iterator ranges `[first1, last1)` and `[first2, last2)`.
 * @ingroup DamerauLevenshtein
 */
template <typename InputIt1, typename InputIt2>
size_t damerau_levenshtein_similarity(InputIt1 first1, InputIt1 last1, InputIt2 first2, InputIt2 last2,
                                      size_t score_cutoff = 0)
{
    return detail::DamerauLevenshtein::similarity(first1, last1, first2, last2, score_cutoff, score_cutoff);
}

/**
 * @brief Calculates the Damerau Levenshtein similarity.
 *
 * @ingroup DamerauLevenshtein
 * @tparam Sentence1 sequence type with begin() and end()
 * @tparam Sentence2 sequence type with begin() and end()
 * @param s1 first sequence
 * @param s2 second sequence
 * @param score_cutoff Minimum similarity that is of interest. If the similarity is lower, 0 is returned
 * instead. Default is 0, which deactivates this behaviour.
 * @return similarity between s1 and s2
 */
template <typename Sentence1, typename Sentence2>
size_t damerau_levenshtein_similarity(const Sentence1& s1, const Sentence2& s2, size_t score_cutoff = 0)
{
    return detail::DamerauLevenshtein::similarity(s1, s2, score_cutoff, score_cutoff);
}

/**
 * @brief Overload taking the sequences as iterator ranges `[first1, last1)` and `[first2, last2)`.
 * @ingroup DamerauLevenshtein
 */
template <typename InputIt1, typename InputIt2>
double damerau_levenshtein_normalized_distance(InputIt1 first1, InputIt1 last1, InputIt2 first2,
                                               InputIt2 last2, double score_cutoff = 1.0)
{
    return detail::DamerauLevenshtein::normalized_distance(first1, last1, first2, last2, score_cutoff,
                                                           score_cutoff);
}

/**
 * @brief Calculates the normalized Damerau Levenshtein distance as a double between 0.0 (identical) and 1.0
 * (completely different).
 *
 * @ingroup DamerauLevenshtein
 * @tparam Sentence1 sequence type with begin() and end()
 * @tparam Sentence2 sequence type with begin() and end()
 * @param s1 first sequence
 * @param s2 second sequence
 * @param score_cutoff Score threshold as a float between 0 and 1.0. For a distance > score_cutoff 1.0 is
 * returned instead. Default is 1.0, which deactivates this behaviour.
 * @return normalized distance between s1 and s2
 */
template <typename Sentence1, typename Sentence2>
double damerau_levenshtein_normalized_distance(const Sentence1& s1, const Sentence2& s2,
                                               double score_cutoff = 1.0)
{
    return detail::DamerauLevenshtein::normalized_distance(s1, s2, score_cutoff, score_cutoff);
}

/**
 * @brief Overload taking the sequences as iterator ranges `[first1, last1)` and `[first2, last2)`.
 * @ingroup DamerauLevenshtein
 */
template <typename InputIt1, typename InputIt2>
double damerau_levenshtein_normalized_similarity(InputIt1 first1, InputIt1 last1, InputIt2 first2,
                                                 InputIt2 last2, double score_cutoff = 0.0)
{
    return detail::DamerauLevenshtein::normalized_similarity(first1, last1, first2, last2, score_cutoff,
                                                             score_cutoff);
}

/**
 * @brief Calculates the normalized Damerau Levenshtein similarity as a double between 0.0 (completely
 * different) and 1.0 (identical).
 *
 * @ingroup DamerauLevenshtein
 * @tparam Sentence1 sequence type with begin() and end()
 * @tparam Sentence2 sequence type with begin() and end()
 * @param s1 first sequence
 * @param s2 second sequence
 * @param score_cutoff Score threshold as a float between 0 and 1.0. For a similarity < score_cutoff 0.0 is
 * returned instead. Default is 0.0, which deactivates this behaviour.
 * @return normalized similarity between s1 and s2
 */
template <typename Sentence1, typename Sentence2>
double damerau_levenshtein_normalized_similarity(const Sentence1& s1, const Sentence2& s2,
                                                 double score_cutoff = 0.0)
{
    return detail::DamerauLevenshtein::normalized_similarity(s1, s2, score_cutoff, score_cutoff);
}

#ifdef RAPIDFUZZ_SIMD
namespace experimental {
template <int MaxLen>
struct MultiDamerauLevenshtein : public detail::MultiDistanceBase<MultiDamerauLevenshtein<MaxLen>, size_t, 0,
                                                                  std::numeric_limits<int64_t>::max()> {
private:
    friend detail::MultiDistanceBase<MultiDamerauLevenshtein<MaxLen>, size_t, 0,
                                     std::numeric_limits<int64_t>::max()>;
    friend detail::MultiNormalizedMetricBase<MultiDamerauLevenshtein<MaxLen>, size_t>;

    using VecType = typename std::conditional<
        MaxLen == 8, uint8_t,
        typename std::conditional<MaxLen == 16, uint16_t,
                                  typename std::conditional<MaxLen == 32, uint32_t, uint64_t>::type>::type>::
        type;

public:
    explicit MultiDamerauLevenshtein(size_t count) : storage(count)
    {
        str_lens.resize(result_count());
        str_masks.resize(result_count());
    }

    size_t result_count() const
    {
        return storage.result_count();
    }

    template <typename Sentence1>
    void insert(const Sentence1& s1_)
    {
        insert(detail::to_begin(s1_), detail::to_end(s1_));
    }

    template <typename InputIt1>
    void insert(InputIt1 first1, InputIt1 last1)
    {
        size_t len = static_cast<size_t>(std::distance(first1, last1));
        size_t idx = storage.insert(first1, last1);
        str_lens[idx] = static_cast<VecType>(len);
        /* mask used when computing D[m,j] in the paper 10^(m-1). Empty strings are not handled by it */
        str_masks[idx] = len ? static_cast<VecType>(UINT64_C(1) << (len - 1)) : static_cast<VecType>(0);
        this->track_len(len);
    }

private:
    template <typename InputIt2>
    void _distance(size_t* scores, size_t score_count, const detail::Range<InputIt2>& s2,
                   size_t score_cutoff = std::numeric_limits<size_t>::max()) const
    {
        if (score_count < result_count())
            throw std::invalid_argument("scores has to have >= result_count() elements");

        auto scores_ = detail::MutableRange<size_t>(scores, score_count);
        /* VecType is the integer type with MaxLen bits */
        detail::damerau_levenshtein_bitparallel_simd<VecType>(scores_, storage.PM, str_lens.data(),
                                                              str_masks.data(), s2, score_cutoff);
    }

    static size_t length_best_score(size_t len1, size_t len2)
    {
        return (len1 > len2) ? len1 - len2 : len2 - len1;
    }

    static size_t length_maximum(size_t len1, size_t len2)
    {
        return std::max(len1, len2);
    }

    template <typename InputIt2>
    size_t maximum(size_t s1_idx, const detail::Range<InputIt2>& s2) const
    {
        return length_maximum(str_lens[s1_idx], s2.size());
    }

    size_t get_input_count() const noexcept
    {
        return storage.input_count;
    }

    detail::MultiShortPatternStorage<MaxLen> storage;
    std::vector<VecType> str_lens;
    std::vector<VecType> str_masks;
};

struct MultiDamerauLevenshteinLong : public detail::MultiDistanceBase<MultiDamerauLevenshteinLong, size_t, 0,
                                                                      std::numeric_limits<int64_t>::max()> {
private:
    friend detail::MultiDistanceBase<MultiDamerauLevenshteinLong, size_t, 0,
                                     std::numeric_limits<int64_t>::max()>;
    friend detail::MultiNormalizedMetricBase<MultiDamerauLevenshteinLong, size_t>;

public:
    MultiDamerauLevenshteinLong(size_t count, size_t longest_len) : storage(count, longest_len)
    {}

    size_t result_count() const
    {
        return storage.result_count();
    }

    template <typename Sentence1>
    void insert(const Sentence1& s1_)
    {
        insert(detail::to_begin(s1_), detail::to_end(s1_));
    }

    template <typename InputIt1>
    void insert(InputIt1 first1, InputIt1 last1)
    {
        storage.insert(first1, last1);
        str_lens.push_back(static_cast<size_t>(std::distance(first1, last1)));
        this->track_len(str_lens.back());
    }

private:
    template <typename InputIt2>
    void _distance(size_t* scores, size_t score_count, const detail::Range<InputIt2>& s2,
                   size_t score_cutoff = std::numeric_limits<size_t>::max()) const
    {
        storage.for_each_group(scores, score_count,
                               [&](size_t* group_scores, const detail::BlockPatternMatchVector& PM,
                                   size_t word_offset, size_t words, const size_t* lens1) {
                                   detail::damerau_levenshtein_simd_blockwise(group_scores, PM, word_offset,
                                                                              words, lens1, s2, score_cutoff);
                               });
    }

    static size_t length_best_score(size_t len1, size_t len2)
    {
        return (len1 > len2) ? len1 - len2 : len2 - len1;
    }

    static size_t length_maximum(size_t len1, size_t len2)
    {
        return std::max(len1, len2);
    }

    template <typename InputIt2>
    size_t maximum(size_t s1_idx, const detail::Range<InputIt2>& s2) const
    {
        return length_maximum(str_lens[s1_idx], s2.size());
    }

    size_t get_input_count() const noexcept
    {
        return str_lens.size();
    }

    std::vector<size_t> str_lens;
    detail::MultiLongPatternStorage storage;
};
} /* namespace experimental */
#endif

/**
 * @brief Cached version of the Damerau Levenshtein scorer: stores the preprocessed first sequence, so it can
 * be compared with many sequences faster.
 *
 * Calling the member functions does not modify the object, so an instance can be shared between threads.
 *
 * @ingroup DamerauLevenshtein
 * @tparam CharT1 character type of the stored sequence
 */
template <typename CharT1>
struct CachedDamerauLevenshtein : public detail::CachedDistanceBase<CachedDamerauLevenshtein<CharT1>, size_t,
                                                                    0, std::numeric_limits<int64_t>::max()> {
    /**
     * @brief Overload taking the first sequence as iterator range `[first1, last1)`.
     */
    template <typename InputIt1>
    CachedDamerauLevenshtein(InputIt1 first1, InputIt1 last1)
        : s1(first1, last1), PM(detail::make_range(first1, last1))
    {}

    /**
     * @brief Preprocesses the first sequence.
     * @tparam Sentence1 sequence type with begin() and end()
     * @param s1_ sequence that is compared with the sequences passed to the member functions
     */
    template <typename Sentence1>
    explicit CachedDamerauLevenshtein(const Sentence1& s1_)
        : CachedDamerauLevenshtein(detail::to_begin(s1_), detail::to_end(s1_))
    {}

private:
    friend detail::CachedDistanceBase<CachedDamerauLevenshtein<CharT1>, size_t, 0,
                                      std::numeric_limits<int64_t>::max()>;
    friend detail::CachedNormalizedMetricBase<CachedDamerauLevenshtein<CharT1>>;

    template <typename InputIt2>
    size_t maximum(const detail::Range<InputIt2>& s2) const
    {
        return std::max(s1.size(), s2.size());
    }

    template <typename InputIt2>
    size_t _distance(const detail::Range<InputIt2>& s2, size_t score_cutoff, size_t) const
    {
        return detail::damerau_levenshtein_distance(PM, detail::make_range(s1), s2, score_cutoff);
    }

    std::vector<CharT1> s1;
    detail::BlockPatternMatchVector PM;
};

#ifdef RAPIDFUZZ_DEDUCTION_GUIDES
template <typename Sentence1>
explicit CachedDamerauLevenshtein(const Sentence1& s1_) -> CachedDamerauLevenshtein<char_type<Sentence1>>;

template <typename InputIt1>
CachedDamerauLevenshtein(InputIt1 first1, InputIt1 last1) -> CachedDamerauLevenshtein<iter_value_t<InputIt1>>;
#endif

} // namespace rapidfuzz

#include <stdexcept>

namespace rapidfuzz {
namespace detail {

inline size_t hamming_maximum(size_t len1, size_t len2, bool pad)
{
    if (!pad && len1 != len2) throw std::invalid_argument("Sequences are not the same length.");
    return std::max(len1, len2);
}

class Hamming : public DistanceBase<Hamming, size_t, 0, std::numeric_limits<int64_t>::max(), bool> {
    friend DistanceBase<Hamming, size_t, 0, std::numeric_limits<int64_t>::max(), bool>;
    friend NormalizedMetricBase<Hamming, bool>;

    template <typename InputIt1, typename InputIt2>
    static size_t maximum(const Range<InputIt1>& s1, const Range<InputIt2>& s2, bool pad)
    {
        return hamming_maximum(s1.size(), s2.size(), pad);
    }

    template <typename InputIt1, typename InputIt2>
    static size_t _distance(const Range<InputIt1>& s1, const Range<InputIt2>& s2, bool pad,
                            size_t score_cutoff, size_t)
    {
        size_t min_len = std::min(s1.size(), s2.size());
        size_t dist = maximum(s1, s2, pad);
        auto iter_s1 = s1.begin();
        auto iter_s2 = s2.begin();
        for (size_t i = 0; i < min_len; ++i)
            dist -= bool(*(iter_s1++) == *(iter_s2++));

        return (dist <= score_cutoff) ? dist : score_cutoff + 1;
    }
};

template <typename InputIt1, typename InputIt2>
Editops hamming_editops(const Range<InputIt1>& s1, const Range<InputIt2>& s2, bool pad, size_t)
{
    if (!pad && s1.size() != s2.size()) throw std::invalid_argument("Sequences are not the same length.");

    Editops ops;
    size_t min_len = std::min(s1.size(), s2.size());
    size_t i = 0;
    for (; i < min_len; ++i)
        if (s1[i] != s2[i]) ops.emplace_back(EditType::Replace, i, i);

    for (; i < s1.size(); ++i)
        ops.emplace_back(EditType::Delete, i, s2.size());

    for (; i < s2.size(); ++i)
        ops.emplace_back(EditType::Insert, s1.size(), i);

    ops.set_src_len(s1.size());
    ops.set_dest_len(s2.size());
    return ops;
}

} // namespace detail
} // namespace rapidfuzz

#include <limits>

namespace rapidfuzz {

/** @defgroup Hamming Hamming */

/**
 * @brief Overload taking the sequences as iterator ranges `[first1, last1)` and `[first2, last2)`.
 * @ingroup Hamming
 */
template <typename InputIt1, typename InputIt2>
size_t hamming_distance(InputIt1 first1, InputIt1 last1, InputIt2 first2, InputIt2 last2, bool pad_ = true,
                        size_t score_cutoff = std::numeric_limits<size_t>::max())
{
    return detail::Hamming::distance(first1, last1, first2, last2, pad_, score_cutoff, score_cutoff);
}

/**
 * @brief Calculates the Hamming distance.
 *
 * @ingroup Hamming
 * @tparam Sentence1 sequence type with begin() and end()
 * @tparam Sentence2 sequence type with begin() and end()
 * @param s1 first sequence
 * @param s2 second sequence
 * @param pad_ If true the remaining characters of the longer sequence count as mismatches. If false,
 * sequences of different length throw `std::invalid_argument`. Default is true.
 * @param score_cutoff Maximum distance that is of interest. If the distance is larger, `score_cutoff + 1` is
 * returned instead. Default is the maximum value, which deactivates this behaviour.
 * @return distance between s1 and s2
 */
template <typename Sentence1, typename Sentence2>
size_t hamming_distance(const Sentence1& s1, const Sentence2& s2, bool pad_ = true,
                        size_t score_cutoff = std::numeric_limits<size_t>::max())
{
    return detail::Hamming::distance(s1, s2, pad_, score_cutoff, score_cutoff);
}

/**
 * @brief Overload taking the sequences as iterator ranges `[first1, last1)` and `[first2, last2)`.
 * @ingroup Hamming
 */
template <typename InputIt1, typename InputIt2>
size_t hamming_similarity(InputIt1 first1, InputIt1 last1, InputIt2 first2, InputIt2 last2, bool pad_ = true,
                          size_t score_cutoff = 0)
{
    return detail::Hamming::similarity(first1, last1, first2, last2, pad_, score_cutoff, score_cutoff);
}

/**
 * @brief Calculates the Hamming similarity.
 *
 * @ingroup Hamming
 * @tparam Sentence1 sequence type with begin() and end()
 * @tparam Sentence2 sequence type with begin() and end()
 * @param s1 first sequence
 * @param s2 second sequence
 * @param pad_ If true the remaining characters of the longer sequence count as mismatches. If false,
 * sequences of different length throw `std::invalid_argument`. Default is true.
 * @param score_cutoff Minimum similarity that is of interest. If the similarity is lower, 0 is returned
 * instead. Default is 0, which deactivates this behaviour.
 * @return similarity between s1 and s2
 */
template <typename Sentence1, typename Sentence2>
size_t hamming_similarity(const Sentence1& s1, const Sentence2& s2, bool pad_ = true, size_t score_cutoff = 0)
{
    return detail::Hamming::similarity(s1, s2, pad_, score_cutoff, score_cutoff);
}

/**
 * @brief Overload taking the sequences as iterator ranges `[first1, last1)` and `[first2, last2)`.
 * @ingroup Hamming
 */
template <typename InputIt1, typename InputIt2>
double hamming_normalized_distance(InputIt1 first1, InputIt1 last1, InputIt2 first2, InputIt2 last2,
                                   bool pad_ = true, double score_cutoff = 1.0)
{
    return detail::Hamming::normalized_distance(first1, last1, first2, last2, pad_, score_cutoff,
                                                score_cutoff);
}

/**
 * @brief Calculates the normalized Hamming distance as a double between 0.0 (identical) and 1.0 (completely
 * different).
 *
 * @ingroup Hamming
 * @tparam Sentence1 sequence type with begin() and end()
 * @tparam Sentence2 sequence type with begin() and end()
 * @param s1 first sequence
 * @param s2 second sequence
 * @param pad_ If true the remaining characters of the longer sequence count as mismatches. If false,
 * sequences of different length throw `std::invalid_argument`. Default is true.
 * @param score_cutoff Score threshold as a float between 0 and 1.0. For a distance > score_cutoff 1.0 is
 * returned instead. Default is 1.0, which deactivates this behaviour.
 * @return normalized distance between s1 and s2
 */
template <typename Sentence1, typename Sentence2>
double hamming_normalized_distance(const Sentence1& s1, const Sentence2& s2, bool pad_ = true,
                                   double score_cutoff = 1.0)
{
    return detail::Hamming::normalized_distance(s1, s2, pad_, score_cutoff, score_cutoff);
}

/**
 * @brief Overload taking the sequences as iterator ranges `[first1, last1)` and `[first2, last2)`.
 * @ingroup Hamming
 */
template <typename InputIt1, typename InputIt2>
Editops hamming_editops(InputIt1 first1, InputIt1 last1, InputIt2 first2, InputIt2 last2, bool pad_ = true,
                        size_t score_hint = std::numeric_limits<size_t>::max())
{
    return detail::hamming_editops(detail::make_range(first1, last1), detail::make_range(first2, last2), pad_,
                                   score_hint);
}

/**
 * @brief Calculates the edit operations that turn s1 into s2.
 *
 * @ingroup Hamming
 * @tparam Sentence1 sequence type with begin() and end()
 * @tparam Sentence2 sequence type with begin() and end()
 * @param s1 first sequence
 * @param s2 second sequence
 * @param pad_ If true the remaining characters of the longer sequence count as mismatches. If false,
 * sequences of different length throw `std::invalid_argument`. Default is true.
 * @param score_hint Expected result. Only used to select a faster implementation, never changes the result.
 * Default deactivates this behaviour.
 * @return edit operations required to turn s1 into s2
 */
template <typename Sentence1, typename Sentence2>
Editops hamming_editops(const Sentence1& s1, const Sentence2& s2, bool pad_ = true,
                        size_t score_hint = std::numeric_limits<size_t>::max())
{
    return detail::hamming_editops(detail::make_range(s1), detail::make_range(s2), pad_, score_hint);
}

/**
 * @brief Overload taking the sequences as iterator ranges `[first1, last1)` and `[first2, last2)`.
 * @ingroup Hamming
 */
template <typename InputIt1, typename InputIt2>
double hamming_normalized_similarity(InputIt1 first1, InputIt1 last1, InputIt2 first2, InputIt2 last2,
                                     bool pad_ = true, double score_cutoff = 0.0)
{
    return detail::Hamming::normalized_similarity(first1, last1, first2, last2, pad_, score_cutoff,
                                                  score_cutoff);
}

/**
 * @brief Calculates the normalized Hamming similarity as a double between 0.0 (completely different) and 1.0
 * (identical).
 *
 * @ingroup Hamming
 * @tparam Sentence1 sequence type with begin() and end()
 * @tparam Sentence2 sequence type with begin() and end()
 * @param s1 first sequence
 * @param s2 second sequence
 * @param pad_ If true the remaining characters of the longer sequence count as mismatches. If false,
 * sequences of different length throw `std::invalid_argument`. Default is true.
 * @param score_cutoff Score threshold as a float between 0 and 1.0. For a similarity < score_cutoff 0.0 is
 * returned instead. Default is 0.0, which deactivates this behaviour.
 * @return normalized similarity between s1 and s2
 */
template <typename Sentence1, typename Sentence2>
double hamming_normalized_similarity(const Sentence1& s1, const Sentence2& s2, bool pad_ = true,
                                     double score_cutoff = 0.0)
{
    return detail::Hamming::normalized_similarity(s1, s2, pad_, score_cutoff, score_cutoff);
}

/**
 * @brief Cached version of the Hamming scorer: stores the preprocessed first sequence, so it can be compared
 * with many sequences faster.
 *
 * Calling the member functions does not modify the object, so an instance can be shared between threads.
 *
 * @ingroup Hamming
 * @tparam CharT1 character type of the stored sequence
 */
template <typename CharT1>
struct CachedHamming : public detail::CachedDistanceBase<CachedHamming<CharT1>, size_t, 0,
                                                         std::numeric_limits<int64_t>::max()> {
    /**
     * @brief Overload taking the first sequence as iterator range `[first1, last1)`.
     */
    template <typename InputIt1>
    CachedHamming(InputIt1 first1, InputIt1 last1, bool pad_ = true) : s1(first1, last1), pad(pad_)
    {}

    /**
     * @brief Preprocesses the first sequence.
     * @tparam Sentence1 sequence type with begin() and end()
     * @param s1_ sequence that is compared with the sequences passed to the member functions
     * @param pad_ If true the remaining characters of the longer sequence count as mismatches. If false,
     * sequences of different length throw `std::invalid_argument`. Default is true.
     */
    template <typename Sentence1>
    explicit CachedHamming(const Sentence1& s1_, bool pad_ = true)
        : CachedHamming(detail::to_begin(s1_), detail::to_end(s1_), pad_)
    {}

private:
    friend detail::CachedDistanceBase<CachedHamming<CharT1>, size_t, 0, std::numeric_limits<int64_t>::max()>;
    friend detail::CachedNormalizedMetricBase<CachedHamming<CharT1>>;

    template <typename InputIt2>
    size_t maximum(const detail::Range<InputIt2>& s2) const
    {
        return detail::hamming_maximum(s1.size(), s2.size(), pad);
    }

    template <typename InputIt2>
    size_t _distance(const detail::Range<InputIt2>& s2, size_t score_cutoff, size_t score_hint) const
    {
        return detail::Hamming::distance(s1, s2, pad, score_cutoff, score_hint);
    }

    std::vector<CharT1> s1;
    bool pad;
};

#ifdef RAPIDFUZZ_DEDUCTION_GUIDES
template <typename Sentence1>
explicit CachedHamming(const Sentence1& s1_, bool pad_ = true) -> CachedHamming<char_type<Sentence1>>;

template <typename InputIt1>
CachedHamming(InputIt1 first1, InputIt1 last1, bool pad_ = true) -> CachedHamming<iter_value_t<InputIt1>>;
#endif

} // namespace rapidfuzz

#include <cstring>
#include <limits>

#include <algorithm>
#include <array>

namespace rapidfuzz {
namespace detail {

template <bool RecordMatrix>
struct LCSseqResult;

template <>
struct LCSseqResult<true> {
    ShiftedBitMatrix<uint64_t> S;

    size_t sim;
};

template <>
struct LCSseqResult<false> {
    size_t sim;
};

template <bool RecordMatrix>
LCSseqResult<true>& getMatrixRef(LCSseqResult<RecordMatrix>& res)
{
#if RAPIDFUZZ_IF_CONSTEXPR_AVAILABLE
    return res;
#else
    // this is a hack since the compiler doesn't know early enough that
    // this is never called when the types differ.
    // On C++17 this properly uses if constexpr
    assert(RecordMatrix);
    return reinterpret_cast<LCSseqResult<true>&>(res);
#endif
}

/*
 * An encoded mbleven model table.
 *
 * Each 8-bit integer represents an edit sequence, with using two
 * bits for a single operation.
 *
 * Each Row of 8 integers represent all possible combinations
 * of edit sequences for a gived maximum edit distance and length
 * difference between the two strings, that is below the maximum
 * edit distance
 *
 *   0x1 = 01 = DELETE,
 *   0x2 = 10 = INSERT
 *
 * 0x5 -> DEL + DEL
 * 0x6 -> DEL + INS
 * 0x9 -> INS + DEL
 * 0xA -> INS + INS
 */
static constexpr std::array<std::array<uint8_t, 6>, 14> lcs_seq_mbleven2018_matrix = {{
    /* max edit distance 1 */
    {0},
    /* case does not occur */ /* len_diff 0 */
    {0x01},                   /* len_diff 1 */
    /* max edit distance 2 */
    {0x09, 0x06}, /* len_diff 0 */
    {0x01},       /* len_diff 1 */
    {0x05},       /* len_diff 2 */
    /* max edit distance 3 */
    {0x09, 0x06},       /* len_diff 0 */
    {0x25, 0x19, 0x16}, /* len_diff 1 */
    {0x05},             /* len_diff 2 */
    {0x15},             /* len_diff 3 */
    /* max edit distance 4 */
    {0x96, 0x66, 0x5A, 0x99, 0x69, 0xA5}, /* len_diff 0 */
    {0x25, 0x19, 0x16},                   /* len_diff 1 */
    {0x65, 0x56, 0x95, 0x59},             /* len_diff 2 */
    {0x15},                               /* len_diff 3 */
    {0x55},                               /* len_diff 4 */
}};

template <typename InputIt1, typename InputIt2>
size_t lcs_seq_mbleven2018(const Range<InputIt1>& s1, const Range<InputIt2>& s2, size_t score_cutoff)
{
    auto len1 = s1.size();
    auto len2 = s2.size();
    assert(len1 != 0);
    assert(len2 != 0);

    if (len1 < len2) return lcs_seq_mbleven2018(s2, s1, score_cutoff);

    auto len_diff = len1 - len2;
    size_t max_misses = len1 + len2 - 2 * score_cutoff;
    size_t ops_index = (max_misses + max_misses * max_misses) / 2 + len_diff - 1;
    auto& possible_ops = lcs_seq_mbleven2018_matrix[ops_index];
    size_t max_len = 0;

    for (uint8_t ops : possible_ops) {
        auto iter_s1 = s1.begin();
        auto iter_s2 = s2.begin();
        size_t cur_len = 0;

        if (!ops) break;

        while (iter_s1 != s1.end() && iter_s2 != s2.end()) {
            if (*iter_s1 != *iter_s2) {
                if (!ops) break;
                if (ops & 1)
                    iter_s1++;
                else if (ops & 2)
                    iter_s2++;
#if defined(__GNUC__) && !defined(__clang__) && !defined(__ICC) && __GNUC__ < 10
#    pragma GCC diagnostic push
#    pragma GCC diagnostic ignored "-Wconversion"
#endif
                ops >>= 2;
#if defined(__GNUC__) && !defined(__clang__) && !defined(__ICC) && __GNUC__ < 10
#    pragma GCC diagnostic pop
#endif
            }
            else {
                cur_len++;
                iter_s1++;
                iter_s2++;
            }
        }

        max_len = std::max(max_len, cur_len);
    }

    return (max_len >= score_cutoff) ? max_len : 0;
}

#ifdef RAPIDFUZZ_SIMD
template <typename VecType, typename InputIt, int _lto_hack = RAPIDFUZZ_LTO_HACK>
void lcs_simd(MutableRange<size_t> scores, const BlockPatternMatchVector& block, const Range<InputIt>& s2,
              size_t score_cutoff) noexcept
{
#    ifdef RAPIDFUZZ_AVX2
    using namespace simd_avx2;
#    elif defined(RAPIDFUZZ_NEON)
    using namespace simd_neon;
#    else
    using namespace simd_sse2;
#    endif
    auto score_iter = scores.begin();
    static constexpr size_t vecs = native_simd<uint64_t>::size;
    assert(block.size() % vecs == 0);

    static constexpr size_t interleaveCount = 3;

    size_t cur_vec = 0;
    for (; cur_vec + interleaveCount * vecs <= block.size(); cur_vec += interleaveCount * vecs) {
        std::array<native_simd<VecType>, interleaveCount> S;
        unroll<size_t, interleaveCount>([&](size_t j) { S[j] = static_cast<VecType>(-1); });

        for (const auto& ch : s2) {
            unroll<size_t, interleaveCount>([&](size_t j) {
                native_simd<VecType> Matches(block.get_row(cur_vec + j * vecs, ch));
                native_simd<VecType> u = S[j] & Matches;
                S[j] = (S[j] + u) | (S[j] - u);
            });
        }

        unroll<size_t, interleaveCount>([&](size_t j) {
            auto counts = popcount(~S[j]);
            unroll<size_t, counts.size()>([&](size_t i) {
                *score_iter = (counts[i] >= score_cutoff) ? static_cast<size_t>(counts[i]) : 0;
                score_iter++;
            });
        });
    }

    for (; cur_vec < block.size(); cur_vec += vecs) {
        native_simd<VecType> S = static_cast<VecType>(-1);

        for (const auto& ch : s2) {
            native_simd<VecType> Matches(block.get_row(cur_vec, ch));
            native_simd<VecType> u = S & Matches;
            S = (S + u) | (S - u);
        }

        auto counts = popcount(~S);
        unroll<size_t, counts.size()>([&](size_t i) {
            *score_iter = (counts[i] >= score_cutoff) ? static_cast<size_t>(counts[i]) : 0;
            score_iter++;
        });
    }
}

#endif

template <size_t N, bool RecordMatrix, typename PMV, typename InputIt2>
auto lcs_unroll(const PMV& block, const Range<InputIt2>& s2, size_t score_cutoff = 0)
    -> LCSseqResult<RecordMatrix>
{
    static constexpr size_t group_size = PMV::group_size;
    static constexpr bool extended_ascii_only = PMV::template extended_ascii_only<iter_value_t<InputIt2>>();
    static constexpr size_t row_count = (N + group_size - 1) / group_size;

    uint64_t S[N];
    unroll<size_t, N>([&](size_t i) { S[i] = ~UINT64_C(0); });

    LCSseqResult<RecordMatrix> res;
    RAPIDFUZZ_IF_CONSTEXPR (RecordMatrix) {
        auto& res_ = getMatrixRef(res);
        res_.S = ShiftedBitMatrix<uint64_t>(s2.size(), N, ~UINT64_C(0));
    }

    auto iter_s2 = s2.begin();
    for (size_t i = 0; i < s2.size(); ++i) {
        uint64_t carry = 0;
        /* 1 byte characters are read using get, which allows GCC to fold the row offset into the loads */
        const uint64_t* PM_rows[row_count] = {};
        unroll<size_t, extended_ascii_only ? 0 : row_count>(
            [&](size_t row) { PM_rows[row] = block.get_row(row * group_size, *iter_s2); });

        static constexpr size_t unroll_factor = 3;
        for (unsigned int j = 0; j < N / unroll_factor; ++j) {
            unroll<size_t, unroll_factor>([&](size_t word_) {
                size_t word = word_ + j * unroll_factor;
                uint64_t Matches = extended_ascii_only ? block.get(word, *iter_s2)
                                                       : PM_rows[word / group_size][word % group_size];
                uint64_t u = S[word] & Matches;
                uint64_t x = addc64(S[word], u, carry, &carry);
                S[word] = x | (S[word] - u);

                RAPIDFUZZ_IF_CONSTEXPR (RecordMatrix) {
                    auto& res_ = getMatrixRef(res);
                    res_.S[i][word] = S[word];
                }
            });
        }

        unroll<size_t, N % unroll_factor>([&](size_t word_) {
            size_t word = word_ + N / unroll_factor * unroll_factor;
            uint64_t Matches = extended_ascii_only ? block.get(word, *iter_s2)
                                                   : PM_rows[word / group_size][word % group_size];
            uint64_t u = S[word] & Matches;
            uint64_t x = addc64(S[word], u, carry, &carry);
            S[word] = x | (S[word] - u);

            RAPIDFUZZ_IF_CONSTEXPR (RecordMatrix) {
                auto& res_ = getMatrixRef(res);
                res_.S[i][word] = S[word];
            }
        });

        iter_s2++;
    }

    res.sim = 0;
    unroll<size_t, N>([&](size_t i) { res.sim += popcount(~S[i]); });

    if (res.sim < score_cutoff) res.sim = 0;

    return res;
}

/**
 * implementation is following the paper Bit-Parallel LCS-length Computation Revisited
 * from Heikki Hyyrö
 *
 * The paper refers to s1 as m and s2 as n
 */
template <bool RecordMatrix, typename PMV, typename InputIt2>
auto lcs_blockwise(const PMV& PM, size_t len1, const Range<InputIt2>& s2, size_t score_cutoff = 0)
    -> LCSseqResult<RecordMatrix>
{
    assert(score_cutoff <= len1);
    assert(score_cutoff <= s2.size());

    size_t word_size = sizeof(uint64_t) * 8;
    size_t words = PM.size();
    std::vector<uint64_t> S(words, ~UINT64_C(0));

    size_t band_width_left = len1 - score_cutoff;
    size_t band_width_right = s2.size() - score_cutoff;

    LCSseqResult<RecordMatrix> res;
    RAPIDFUZZ_IF_CONSTEXPR (RecordMatrix) {
        auto& res_ = getMatrixRef(res);
        size_t full_band = band_width_left + 1 + band_width_right;
        size_t full_band_words = std::min(words, full_band / word_size + 2);
        res_.S = ShiftedBitMatrix<uint64_t>(s2.size(), full_band_words, ~UINT64_C(0));
    }

    /* first_block is the index of the first block in Ukkonen band. */
    size_t first_block = 0;
    size_t last_block = std::min(words, ceil_div(band_width_left + 1, word_size));

    auto iter_s2 = s2.begin();
    for (size_t row = 0; row < s2.size(); ++row) {
        uint64_t carry = 0;

        RAPIDFUZZ_IF_CONSTEXPR (RecordMatrix) {
            auto& res_ = getMatrixRef(res);
            res_.S.set_offset(row, static_cast<ptrdiff_t>(first_block * word_size));
        }

        for (size_t word = first_block; word < last_block;) {
            const uint64_t* PM_row = PM.get_row(word, *iter_s2);
            size_t group_end = last_block;
            RAPIDFUZZ_IF_CONSTEXPR (!PMV::template extended_ascii_only<iter_value_t<InputIt2>>())
                group_end = std::min(last_block, (word / PMV::group_size + 1) * PMV::group_size);

            for (; word < group_end; ++word) {
                const uint64_t Matches = *PM_row++;
                uint64_t Stemp = S[word];

                uint64_t u = Stemp & Matches;

                uint64_t x = addc64(Stemp, u, carry, &carry);
                S[word] = x | (Stemp - u);

                RAPIDFUZZ_IF_CONSTEXPR (RecordMatrix) {
                    auto& res_ = getMatrixRef(res);
                    res_.S[row][word - first_block] = S[word];
                }
            }
        }

        if (row > band_width_right) first_block = (row - band_width_right) / word_size;

        if (row + 2 + band_width_left <= len1) last_block = ceil_div(row + 2 + band_width_left, word_size);

        iter_s2++;
    }

    res.sim = 0;
    for (uint64_t Stemp : S)
        res.sim += popcount(~Stemp);

    if (res.sim < score_cutoff) res.sim = 0;

    return res;
}

template <typename PMV, typename InputIt2>
size_t longest_common_subsequence(const PMV& PM, size_t len1, const Range<InputIt2>& s2, size_t score_cutoff)
{
    assert(score_cutoff <= len1);
    assert(score_cutoff <= s2.size());

    size_t word_size = sizeof(uint64_t) * 8;
    size_t words = PM.size();
    size_t band_width_left = len1 - score_cutoff;
    size_t band_width_right = s2.size() - score_cutoff;
    size_t full_band = band_width_left + 1 + band_width_right;
    size_t full_band_words = std::min(words, full_band / word_size + 2);

    if (full_band_words < words) return lcs_blockwise<false>(PM, len1, s2, score_cutoff).sim;

    auto nr = ceil_div(len1, 64);
    switch (nr) {
    case 0: return 0;
    case 1: return lcs_unroll<1, false>(PM, s2, score_cutoff).sim;
    case 2: return lcs_unroll<2, false>(PM, s2, score_cutoff).sim;
    case 3: return lcs_unroll<3, false>(PM, s2, score_cutoff).sim;
    case 4: return lcs_unroll<4, false>(PM, s2, score_cutoff).sim;
    case 5: return lcs_unroll<5, false>(PM, s2, score_cutoff).sim;
    case 6: return lcs_unroll<6, false>(PM, s2, score_cutoff).sim;
    case 7: return lcs_unroll<7, false>(PM, s2, score_cutoff).sim;
    case 8: return lcs_unroll<8, false>(PM, s2, score_cutoff).sim;
    default: return lcs_blockwise<false>(PM, len1, s2, score_cutoff).sim;
    }
}

template <typename InputIt1, typename InputIt2>
size_t longest_common_subsequence(const Range<InputIt1>& s1, const Range<InputIt2>& s2, size_t score_cutoff)
{
    if (s1.empty()) return 0;
    if (s1.size() <= 64)
        return longest_common_subsequence(PatternMatchVector(s1), s1.size(), s2, score_cutoff);

    return longest_common_subsequence(BlockPatternMatchVector(s1), s1.size(), s2, score_cutoff);
}

/**
 * @brief one round of the O(ND) algorithm: extends all paths with d - 1 edits by one edit
 *
 * V[k] is the furthest x on diagonal k = x - y. The strings are accessed through a and b, so the same
 * function can be used for the reverse search on the reversed strings.
 *
 * @param touched
 *   true once a point reached the last row or column. As long as this did not happen no neighbour can be
 *   outside of the matrix, so the bounds checks can be skipped.
 * @return the furthest x of this round
 */
template <typename InputIt1, typename InputIt2>
ptrdiff_t lcs_myers_round(ptrdiff_t* V, ptrdiff_t d, ptrdiff_t len1, ptrdiff_t len2, ptrdiff_t k_lo,
                          ptrdiff_t k_hi, InputIt1 a, InputIt2 b, bool& touched)
{
    constexpr ptrdiff_t invalid = std::numeric_limits<ptrdiff_t>::min() / 4;
    ptrdiff_t max_x = 0;
    (void)d;

    if (!touched) {
        bool reached_end = false;
        for (ptrdiff_t k = k_lo; k <= k_hi; k += 2) {
            /* move down (from k + 1) or right (from k - 1). The neighbours outside of the explored
             * diagonals are invalid, so they are never chosen */
            ptrdiff_t x = std::max<ptrdiff_t>(V[k - 1] + 1, V[k + 1]);
            /* the end of the diagonal depends on k only */
            size_t limit = static_cast<size_t>(std::min<ptrdiff_t>(len1, len2 + k) - x);
            size_t snake = common_prefix_length(a + x, b + (x - k), limit);
            reached_end |= (snake == limit);
            x += static_cast<ptrdiff_t>(snake);
            V[k] = x;
            max_x = std::max(max_x, x);
        }
        touched = reached_end;
    }
    else {
        for (ptrdiff_t k = k_lo; k <= k_hi; k += 2) {
            ptrdiff_t x = std::max<ptrdiff_t>(V[k - 1] + 1, V[k + 1]);
            ptrdiff_t y = x - k;
            if (x < 0 || x > len1 || y < 0 || y > len2) {
                V[k] = invalid;
                continue;
            }

            size_t limit = static_cast<size_t>(std::min<ptrdiff_t>(len1 - x, len2 - y));
            x += static_cast<ptrdiff_t>(common_prefix_length(a + x, b + y, limit));
            V[k] = x;
            max_x = std::max(max_x, x);
        }
    }

    return max_x;
}

/**
 * @brief Indel distance using the bidirectional variant of the O(ND) algorithm of Myers (1986).
 *
 * For every edit distance d the furthest point reached on each diagonal is stored. Matching characters
 * are followed for free, so the runtime is O(N + D^2) when the differences are spread out and O(N * D) in
 * the worst case. This beats the bit-parallel algorithms when D << N, but is much slower when D is large.
 *
 * A forward search from the start and a reverse search from the end are advanced alternately until they
 * overlap. Each of them only needs to find about D / 2 edits, which halves the number of diagonals
 * (D^2 / 4 instead of D^2 / 2).
 */
template <typename InputIt1, typename InputIt2>
size_t lcs_seq_myers_bidirectional(const Range<InputIt1>& s1, const Range<InputIt2>& s2, size_t max)
{
    using Char1 = iter_value_t<InputIt1>;
    using Char2 = iter_value_t<InputIt2>;

    if (abs_diff(s1.size(), s2.size()) > max) return max + 1;
    max = std::min(max, s1.size() + s2.size());

    const ptrdiff_t len1 = static_cast<ptrdiff_t>(s1.size());
    const ptrdiff_t len2 = static_cast<ptrdiff_t>(s2.size());
    const ptrdiff_t delta = len1 - len2;
    const bool delta_odd = (delta & 1) != 0;
    constexpr ptrdiff_t invalid = std::numeric_limits<ptrdiff_t>::min() / 4;

    /* the reverse search is a forward search on the reversed strings */
    std::vector<Char1> rev1(s1.size());
    std::vector<Char2> rev2(s2.size());
    std::reverse_copy(s1.begin(), s1.end(), rev1.begin());
    std::reverse_copy(s2.begin(), s2.end(), rev2.begin());
    const Char1* const rev1_first = rev1.data();
    const Char2* const rev2_first = rev2.data();

    /* every search only needs to find about half of the edits */
    const ptrdiff_t max_rounds = static_cast<ptrdiff_t>(max / 2) + 1;
    const ptrdiff_t half = max_rounds + 1;
    std::vector<ptrdiff_t> storage_f(static_cast<size_t>(2 * half + 3), invalid);
    std::vector<ptrdiff_t> storage_r(static_cast<size_t>(2 * half + 3), invalid);
    ptrdiff_t* const Vf = storage_f.data() + half + 1;
    ptrdiff_t* const Vr = storage_r.data() + half + 1;
    Vf[1] = 0;
    Vr[1] = 0;

    bool touched_f = false;
    bool touched_r = false;
    ptrdiff_t max_f = 0;
    ptrdiff_t max_r = 0;

    /* The searches overlap, when a point of the forward search is at or behind a point of the reverse
     * search on the same diagonal. A diagonal k of the forward search is diagonal delta - k for the reverse
     * search */
    auto overlap = [&](const ptrdiff_t* cur, const ptrdiff_t* other, ptrdiff_t k_lo, ptrdiff_t k_hi) {
        ptrdiff_t lo = std::max(k_lo, delta - half);
        const ptrdiff_t hi = std::min(k_hi, delta + half);
        if ((lo - k_lo) & 1) ++lo;
        for (ptrdiff_t k = lo; k <= hi; k += 2) {
            if (cur[k] + other[delta - k] >= len1) return true;
        }
        return false;
    };

    for (ptrdiff_t d = 0; d <= max_rounds; ++d) {
        /* diagonals outside of [-len2, len1] are outside of the matrix.
         * Only diagonals with the same parity as d are reachable */
        const ptrdiff_t k_lo = std::max<ptrdiff_t>(-d, -len2 + ((d + len2) & 1));
        const ptrdiff_t k_hi = std::min<ptrdiff_t>(d, len1 - ((d + len1) & 1));

        max_f = lcs_myers_round(Vf, d, len1, len2, k_lo, k_hi, s1.begin(), s2.begin(), touched_f);
        /* odd delta: the search ends in a forward round, using the reverse round before it */
        if (delta_odd && d > 0 && max_f + max_r >= len1 && overlap(Vf, Vr, k_lo, k_hi)) {
            size_t dist = static_cast<size_t>(2 * d - 1);
            return (dist <= max) ? dist : max + 1;
        }

        max_r = lcs_myers_round(Vr, d, len1, len2, k_lo, k_hi, rev1_first, rev2_first, touched_r);
        /* even delta: the search ends in a reverse round, using the forward round of the same d */
        if (!delta_odd && max_f + max_r >= len1 && overlap(Vr, Vf, k_lo, k_hi)) {
            size_t dist = static_cast<size_t>(2 * d);
            return (dist <= max) ? dist : max + 1;
        }
    }

    return max + 1;
}

/**
 * The O(ND) algorithm is only faster than the bit-parallel algorithms for few differences. So it is only
 * used when the score cutoff limits the number of differences to a small fraction of the length, where
 * it was measured to be faster than the banded bit-parallel algorithm. It uses direct comparisons of the
 * characters, which are only fast for pointers to the same integral type. Wider characters make the
 * bit-parallel algorithm slower, so more differences are allowed for them.
 *
 * @return true when sim was calculated
 */
template <typename InputIt1, typename InputIt2>
rapidfuzz::rf_enable_if_t<use_word_compare<InputIt1, InputIt2>::value, bool>
lcs_seq_try_myers(const Range<InputIt1>& s1, const Range<InputIt2>& s2, size_t score_cutoff, size_t& sim)
{
    constexpr size_t min_len = 256;
    size_t len1 = s1.size();
    size_t len2 = s2.size();
    if (std::min(len1, len2) < min_len) return false;

    size_t max_misses = len1 + len2 - 2 * score_cutoff;
    size_t budget = std::max(len1, len2) / (sizeof(iter_value_t<InputIt1>) == 1 ? 40 : 25);
    if (max_misses > budget) return false;

    size_t dist = lcs_seq_myers_bidirectional(s1, s2, max_misses);
    sim = (dist <= max_misses) ? (len1 + len2 - dist) / 2 : 0;
    return true;
}

template <typename InputIt1, typename InputIt2>
rapidfuzz::rf_enable_if_t<!use_word_compare<InputIt1, InputIt2>::value, bool>
lcs_seq_try_myers(const Range<InputIt1>&, const Range<InputIt2>&, size_t, size_t&)
{
    return false;
}

template <typename InputIt1, typename InputIt2>
size_t lcs_seq_similarity(const BlockPatternMatchVector& block, Range<InputIt1> s1, Range<InputIt2> s2,
                          size_t score_cutoff)
{
    auto len1 = s1.size();
    auto len2 = s2.size();

    if (score_cutoff > len1 || score_cutoff > len2) return 0;

    size_t max_misses = len1 + len2 - 2 * score_cutoff;

    /* no edits are allowed */
    if (max_misses == 0 || (max_misses == 1 && len1 == len2)) return s1 == s2 ? len1 : 0;

    if (max_misses < abs_diff(len1, len2)) return 0;

    // do this first, since we can not remove any affix in encoded form
    if (max_misses >= 5) return longest_common_subsequence(block, s1.size(), s2, score_cutoff);

    /* common affix does not effect Levenshtein distance */
    StringAffix affix = remove_common_affix(s1, s2);
    size_t lcs_sim = affix.prefix_len + affix.suffix_len;
    if (!s1.empty() && !s2.empty()) {
        size_t adjusted_cutoff = score_cutoff >= lcs_sim ? score_cutoff - lcs_sim : 0;
        lcs_sim += lcs_seq_mbleven2018(s1, s2, adjusted_cutoff);
    }

    return (lcs_sim >= score_cutoff) ? lcs_sim : 0;
}

template <typename InputIt1, typename InputIt2>
size_t lcs_seq_similarity(Range<InputIt1> s1, Range<InputIt2> s2, size_t score_cutoff)
{
    auto len1 = s1.size();
    auto len2 = s2.size();

    // Swapping the strings so the second string is shorter
    if (len1 < len2) return lcs_seq_similarity(s2, s1, score_cutoff);

    if (score_cutoff > len1 || score_cutoff > len2) return 0;

    size_t max_misses = len1 + len2 - 2 * score_cutoff;

    /* no edits are allowed */
    if (max_misses == 0 || (max_misses == 1 && len1 == len2)) return s1 == s2 ? len1 : 0;

    if (max_misses < abs_diff(len1, len2)) return 0;

    /* common affix does not effect Levenshtein distance */
    StringAffix affix = remove_common_affix(s1, s2);
    size_t lcs_sim = affix.prefix_len + affix.suffix_len;
    if (s1.size() && s2.size()) {
        size_t adjusted_cutoff = score_cutoff >= lcs_sim ? score_cutoff - lcs_sim : 0;
        size_t sim = 0;
        if (max_misses < 5)
            lcs_sim += lcs_seq_mbleven2018(s1, s2, adjusted_cutoff);
        else if (lcs_seq_try_myers(s1, s2, adjusted_cutoff, sim))
            lcs_sim += sim;
        else
            lcs_sim += longest_common_subsequence(s1, s2, adjusted_cutoff);
    }

    return (lcs_sim >= score_cutoff) ? lcs_sim : 0;
}

/**
 * @brief recover alignment from bitparallel LCS matrix
 */
template <typename InputIt1, typename InputIt2>
void recover_alignment(Editops& editops, const Range<InputIt1>& s1, const Range<InputIt2>& s2,
                       const LCSseqResult<true>& matrix, size_t src_pos, size_t dest_pos, size_t editop_pos)
{
    size_t len1 = s1.size();
    size_t len2 = s2.size();
    size_t dist = len1 + len2 - 2 * matrix.sim;

#ifndef NDEBUG
    size_t band_width_right = s2.size() - matrix.sim;
#endif

    auto col = len1;
    auto row = len2;

    while (row && col) {
        /* Deletion */
        if (matrix.S.test_bit(row - 1, col - 1)) {
            assert(dist > 0);
            assert(static_cast<ptrdiff_t>(col) >=
                   static_cast<ptrdiff_t>(row) - static_cast<ptrdiff_t>(band_width_right));
            dist--;
            col--;
            editops[editop_pos + dist].type = EditType::Delete;
            editops[editop_pos + dist].src_pos = col + src_pos;
            editops[editop_pos + dist].dest_pos = row + dest_pos;
        }
        else {
            row--;

            /* Insertion */
            if (row && !(matrix.S.test_bit(row - 1, col - 1))) {
                assert(dist > 0);
                dist--;
                editops[editop_pos + dist].type = EditType::Insert;
                editops[editop_pos + dist].src_pos = col + src_pos;
                editops[editop_pos + dist].dest_pos = row + dest_pos;
            }
            /* Match */
            else {
                col--;
                assert(s1[col] == s2[row]);
            }
        }
    }

    while (col) {
        dist--;
        col--;
        editops[editop_pos + dist].type = EditType::Delete;
        editops[editop_pos + dist].src_pos = col + src_pos;
        editops[editop_pos + dist].dest_pos = row + dest_pos;
    }

    while (row) {
        dist--;
        row--;
        editops[editop_pos + dist].type = EditType::Insert;
        editops[editop_pos + dist].src_pos = col + src_pos;
        editops[editop_pos + dist].dest_pos = row + dest_pos;
    }
}

template <typename InputIt1, typename InputIt2>
LCSseqResult<true> lcs_matrix(const Range<InputIt1>& s1, const Range<InputIt2>& s2)
{
    size_t nr = ceil_div(s1.size(), 64);
    switch (nr) {
    case 0:
    {
        LCSseqResult<true> res;
        res.sim = 0;
        return res;
    }
    case 1: return lcs_unroll<1, true>(PatternMatchVector(s1), s2);
    case 2: return lcs_unroll<2, true>(BlockPatternMatchVector(s1), s2);
    case 3: return lcs_unroll<3, true>(BlockPatternMatchVector(s1), s2);
    case 4: return lcs_unroll<4, true>(BlockPatternMatchVector(s1), s2);
    case 5: return lcs_unroll<5, true>(BlockPatternMatchVector(s1), s2);
    case 6: return lcs_unroll<6, true>(BlockPatternMatchVector(s1), s2);
    case 7: return lcs_unroll<7, true>(BlockPatternMatchVector(s1), s2);
    case 8: return lcs_unroll<8, true>(BlockPatternMatchVector(s1), s2);
    default: return lcs_blockwise<true>(BlockPatternMatchVector(s1), s1.size(), s2);
    }
}

inline size_t lcs_cutoff_from_max_dist(size_t len1, size_t len2, size_t max)
{
    assert(max >= abs_diff(len1, len2));
    if (max >= len1 + len2) return 0;
    return (len1 + len2 - max + 1) / 2;
}

template <typename InputIt1, typename InputIt2>
LCSseqResult<true> lcs_matrix_banded(const Range<InputIt1>& s1, const Range<InputIt2>& s2, size_t max)
{
    size_t cutoff = lcs_cutoff_from_max_dist(s1.size(), s2.size(), max);
    size_t band_width = (s1.size() - cutoff) + 1 + (s2.size() - cutoff);
    size_t words = ceil_div(s1.size(), 64);
    if (cutoff == 0 || band_width / 64 + 2 >= words) return lcs_matrix(s1, s2);

    return lcs_blockwise<true>(BlockPatternMatchVector(s1), s1.size(), s2, cutoff);
}

template <typename InputIt1, typename InputIt2>
std::vector<size_t> lcs_row(const Range<InputIt1>& s1, const Range<InputIt2>& s2, size_t max, size_t stop_row)
{
    assert(stop_row < s2.size());

    const size_t word_size = sizeof(uint64_t) * 8;
    size_t len1 = s1.size();
    size_t words = ceil_div(len1, word_size);
    std::vector<size_t> scores(len1 + 1, 0);
    if (words == 0) return scores;

    size_t cutoff = lcs_cutoff_from_max_dist(len1, s2.size(), max);
    size_t band_width_left = len1 - cutoff;
    size_t band_width_right = s2.size() - cutoff;

    BlockPatternMatchVector PM(s1);
    std::vector<uint64_t> S(words, ~UINT64_C(0));

    /* first_block is the index of the first block in Ukkonen band. */
    size_t first_block = 0;
    size_t last_block = std::min(words, ceil_div(band_width_left + 1, word_size));

    auto iter_s2 = s2.begin();
    for (size_t row = 0; row <= stop_row; ++row) {
        uint64_t carry = 0;
        for (size_t word = first_block; word < last_block; ++word) {
            const uint64_t Matches = PM.get(word, *iter_s2);
            uint64_t Stemp = S[word];
            uint64_t u = Stemp & Matches;
            uint64_t x = addc64(Stemp, u, carry, &carry);
            S[word] = x | (Stemp - u);
        }

        if (row > band_width_right) first_block = (row - band_width_right) / word_size;

        if (row + 2 + band_width_left <= len1) last_block = ceil_div(row + 2 + band_width_left, word_size);

        iter_s2++;
    }

    for (size_t i = 0; i < len1; ++i) {
        bool bit = (S[i / word_size] >> (i % word_size)) & 1;
        scores[i + 1] = scores[i] + (bit ? 0 : 1);
    }

    return scores;
}

template <typename InputIt1, typename InputIt2>
void lcs_align(Editops& editops, const Range<InputIt1>& s1, const Range<InputIt2>& s2,
               size_t max = std::numeric_limits<size_t>::max(), size_t src_pos = 0, size_t dest_pos = 0,
               size_t editop_pos = 0)
{
    /* upper bound */
    max = std::min(max, s1.size() + s2.size());

    LCSseqResult<true> matrix;
    if (s1.empty() || s2.empty())
        matrix.sim = 0;
    else
        matrix = lcs_matrix_banded(s1, s2, max);

    size_t dist = s1.size() + s2.size() - 2 * matrix.sim;
    assert(dist <= max);
    if (dist != 0) {
        if (editops.size() == 0) editops.resize(dist);

        recover_alignment(editops, s1, s2, matrix, src_pos, dest_pos, editop_pos);
    }
}

struct LCSHirschbergPos {
    size_t left_sim;
    size_t right_sim;
    size_t s1_mid;
    size_t s2_mid;
};

template <typename InputIt1, typename InputIt2>
LCSHirschbergPos find_lcs_hirschberg_pos(const Range<InputIt1>& s1, const Range<InputIt2>& s2, size_t max)
{
    assert(s2.size() > 1);

    LCSHirschbergPos hpos = {};
    size_t len1 = s1.size();
    size_t len2 = s2.size();
    hpos.s2_mid = len2 / 2;

    size_t left_size = hpos.s2_mid;
    size_t right_size = len2 - left_size;
    auto left = lcs_row(s1, s2, max, left_size - 1);
    auto right = lcs_row(s1.reversed(), s2.reversed(), max, right_size - 1);

    /* only positions inside the band are valid */
    size_t cutoff = lcs_cutoff_from_max_dist(len1, len2, max);
    size_t band_left = len1 - cutoff;
    size_t band_right = len2 - cutoff;
    size_t first = hpos.s2_mid > band_right ? hpos.s2_mid - band_right : 0;
    size_t last = std::min(len1, hpos.s2_mid + band_left);

    size_t best = 0;
    bool found = false;
    for (size_t i = first; i <= last; ++i) {
        size_t sim = left[i] + right[len1 - i];
        if (!found || sim > best) {
            found = true;
            best = sim;
            hpos.left_sim = left[i];
            hpos.right_sim = right[len1 - i];
            hpos.s1_mid = i;
        }
    }

    assert(found);
    /* the upper bound was too small */
    if (len1 + len2 - 2 * best > max && max < len1 + len2)
        return find_lcs_hirschberg_pos(s1, s2, max * 2);
    else {
        assert(lcs_seq_similarity(s1, s2, 0) == hpos.left_sim + hpos.right_sim);
        return hpos;
    }
}

template <typename InputIt1, typename InputIt2>
void lcs_align_hirschberg(Editops& editops, Range<InputIt1> s1, Range<InputIt2> s2, size_t src_pos = 0,
                          size_t dest_pos = 0, size_t editop_pos = 0,
                          size_t max = std::numeric_limits<size_t>::max())
{
    /* prefix and suffix are no-ops, which do not need to be added to the editops */
    StringAffix affix = remove_common_affix(s1, s2);
    src_pos += affix.prefix_len;
    dest_pos += affix.prefix_len;

    if (s1.empty() && s2.empty()) return;

    max = std::min(max, s1.size() + s2.size());

    /* size of the (banded) bit matrix in bytes */
    size_t cutoff = lcs_cutoff_from_max_dist(s1.size(), s2.size(), max);
    size_t band_width = (s1.size() - cutoff) + 1 + (s2.size() - cutoff);
    size_t band_words = std::min(ceil_div(s1.size(), 64), band_width / 64 + 2);
    size_t matrix_size = band_words * 8 * s2.size();
    if (matrix_size < 1024 * 1024 || s1.size() < 65 || s2.size() < 10) {
        lcs_align(editops, s1, s2, max, src_pos, dest_pos, editop_pos);
    }
    /* Hirschbergs algorithm */
    else {
        auto hpos = find_lcs_hirschberg_pos(s1, s2, max);
        size_t left_dist = hpos.s1_mid + hpos.s2_mid - 2 * hpos.left_sim;
        size_t right_dist = (s1.size() - hpos.s1_mid) + (s2.size() - hpos.s2_mid) - 2 * hpos.right_sim;

        if (editops.size() == 0) editops.resize(left_dist + right_dist);

        lcs_align_hirschberg(editops, s1.subseq(0, hpos.s1_mid), s2.subseq(0, hpos.s2_mid), src_pos, dest_pos,
                             editop_pos, left_dist);
        lcs_align_hirschberg(editops, s1.subseq(hpos.s1_mid), s2.subseq(hpos.s2_mid), src_pos + hpos.s1_mid,
                             dest_pos + hpos.s2_mid, editop_pos + left_dist, right_dist);
    }
}

template <typename InputIt1, typename InputIt2>
Editops lcs_seq_editops(Range<InputIt1> s1, Range<InputIt2> s2, size_t score_hint)
{
    Editops editops;
    size_t max = std::numeric_limits<size_t>::max();

    /* score_hint leads to calculating the distance twice
     * 1) to find the real distance, which allows a band in the second step
     * 2) to find the alignment
     * this is only worth it when a large part of the matrix can be skipped.
     * Without a score_hint the alignment is calculated directly. */
    size_t len1 = s1.size();
    size_t len2 = s2.size();
    if (score_hint != std::numeric_limits<size_t>::max() && 2 * score_hint < std::max(len1, len2)) {
        /* a wrong hint only affects the runtime and never the result */
        size_t guess = std::max<size_t>({abs_diff(len1, len2), score_hint, 64});
        while (guess < std::max(len1, len2) / 4) {
            size_t cutoff = lcs_cutoff_from_max_dist(len1, len2, guess);
            size_t sim = lcs_seq_similarity(s1, s2, cutoff);
            if (sim >= cutoff) {
                max = len1 + len2 - 2 * sim;
                break;
            }
            guess *= 2;
        }
    }

    lcs_align_hirschberg(editops, s1, s2, 0, 0, 0, max);
    editops.set_src_len(s1.size());
    editops.set_dest_len(s2.size());
    return editops;
}

class LCSseq : public SimilarityBase<LCSseq, size_t, 0, std::numeric_limits<int64_t>::max()> {
    friend SimilarityBase<LCSseq, size_t, 0, std::numeric_limits<int64_t>::max()>;
    friend NormalizedMetricBase<LCSseq>;

    template <typename InputIt1, typename InputIt2>
    static size_t maximum(const Range<InputIt1>& s1, const Range<InputIt2>& s2)
    {
        return std::max(s1.size(), s2.size());
    }

    template <typename InputIt1, typename InputIt2>
    static size_t _similarity(const Range<InputIt1>& s1, const Range<InputIt2>& s2, size_t score_cutoff,
                              size_t)
    {
        return lcs_seq_similarity(s1, s2, score_cutoff);
    }
};

} // namespace detail
} // namespace rapidfuzz

#include <algorithm>
#include <limits>

namespace rapidfuzz {

/** @defgroup LCSseq LCSseq */

/**
 * @brief Overload taking the sequences as iterator ranges `[first1, last1)` and `[first2, last2)`.
 * @ingroup LCSseq
 */
template <typename InputIt1, typename InputIt2>
size_t lcs_seq_distance(InputIt1 first1, InputIt1 last1, InputIt2 first2, InputIt2 last2,
                        size_t score_cutoff = std::numeric_limits<size_t>::max())
{
    return detail::LCSseq::distance(first1, last1, first2, last2, score_cutoff, score_cutoff);
}

/**
 * @brief Calculates the longest common subsequence distance.
 *
 * @ingroup LCSseq
 * @tparam Sentence1 sequence type with begin() and end()
 * @tparam Sentence2 sequence type with begin() and end()
 * @param s1 first sequence
 * @param s2 second sequence
 * @param score_cutoff Maximum distance that is of interest. If the distance is larger, `score_cutoff + 1` is
 * returned instead. Default is the maximum value, which deactivates this behaviour.
 * @return distance between s1 and s2
 */
template <typename Sentence1, typename Sentence2>
size_t lcs_seq_distance(const Sentence1& s1, const Sentence2& s2,
                        size_t score_cutoff = std::numeric_limits<size_t>::max())
{
    return detail::LCSseq::distance(s1, s2, score_cutoff, score_cutoff);
}

/**
 * @brief Overload taking the sequences as iterator ranges `[first1, last1)` and `[first2, last2)`.
 * @ingroup LCSseq
 */
template <typename InputIt1, typename InputIt2>
size_t lcs_seq_similarity(InputIt1 first1, InputIt1 last1, InputIt2 first2, InputIt2 last2,
                          size_t score_cutoff = 0)
{
    return detail::LCSseq::similarity(first1, last1, first2, last2, score_cutoff, score_cutoff);
}

/**
 * @brief Calculates the longest common subsequence similarity.
 *
 * @ingroup LCSseq
 * @tparam Sentence1 sequence type with begin() and end()
 * @tparam Sentence2 sequence type with begin() and end()
 * @param s1 first sequence
 * @param s2 second sequence
 * @param score_cutoff Minimum similarity that is of interest. If the similarity is lower, 0 is returned
 * instead. Default is 0, which deactivates this behaviour.
 * @return similarity between s1 and s2
 */
template <typename Sentence1, typename Sentence2>
size_t lcs_seq_similarity(const Sentence1& s1, const Sentence2& s2, size_t score_cutoff = 0)
{
    return detail::LCSseq::similarity(s1, s2, score_cutoff, score_cutoff);
}

/**
 * @brief Overload taking the sequences as iterator ranges `[first1, last1)` and `[first2, last2)`.
 * @ingroup LCSseq
 */
template <typename InputIt1, typename InputIt2>
double lcs_seq_normalized_distance(InputIt1 first1, InputIt1 last1, InputIt2 first2, InputIt2 last2,
                                   double score_cutoff = 1.0)
{
    return detail::LCSseq::normalized_distance(first1, last1, first2, last2, score_cutoff, score_cutoff);
}

/**
 * @brief Calculates the normalized longest common subsequence distance as a double between 0.0 (identical)
 * and 1.0 (completely different).
 *
 * @ingroup LCSseq
 * @tparam Sentence1 sequence type with begin() and end()
 * @tparam Sentence2 sequence type with begin() and end()
 * @param s1 first sequence
 * @param s2 second sequence
 * @param score_cutoff Score threshold as a float between 0 and 1.0. For a distance > score_cutoff 1.0 is
 * returned instead. Default is 1.0, which deactivates this behaviour.
 * @return normalized distance between s1 and s2
 */
template <typename Sentence1, typename Sentence2>
double lcs_seq_normalized_distance(const Sentence1& s1, const Sentence2& s2, double score_cutoff = 1.0)
{
    return detail::LCSseq::normalized_distance(s1, s2, score_cutoff, score_cutoff);
}

/**
 * @brief Overload taking the sequences as iterator ranges `[first1, last1)` and `[first2, last2)`.
 * @ingroup LCSseq
 */
template <typename InputIt1, typename InputIt2>
double lcs_seq_normalized_similarity(InputIt1 first1, InputIt1 last1, InputIt2 first2, InputIt2 last2,
                                     double score_cutoff = 0.0)
{
    return detail::LCSseq::normalized_similarity(first1, last1, first2, last2, score_cutoff, score_cutoff);
}

/**
 * @brief Calculates the normalized longest common subsequence similarity as a double between 0.0 (completely
 * different) and 1.0 (identical).
 *
 * @ingroup LCSseq
 * @tparam Sentence1 sequence type with begin() and end()
 * @tparam Sentence2 sequence type with begin() and end()
 * @param s1 first sequence
 * @param s2 second sequence
 * @param score_cutoff Score threshold as a float between 0 and 1.0. For a similarity < score_cutoff 0.0 is
 * returned instead. Default is 0.0, which deactivates this behaviour.
 * @return normalized similarity between s1 and s2
 */
template <typename Sentence1, typename Sentence2>
double lcs_seq_normalized_similarity(const Sentence1& s1, const Sentence2& s2, double score_cutoff = 0.0)
{
    return detail::LCSseq::normalized_similarity(s1, s2, score_cutoff, score_cutoff);
}

/**
 * @brief Overload taking the sequences as iterator ranges `[first1, last1)` and `[first2, last2)`.
 * @ingroup LCSseq
 */
template <typename InputIt1, typename InputIt2>
Editops lcs_seq_editops(InputIt1 first1, InputIt1 last1, InputIt2 first2, InputIt2 last2,
                        size_t score_hint = std::numeric_limits<size_t>::max())
{
    return detail::lcs_seq_editops(detail::make_range(first1, last1), detail::make_range(first2, last2),
                                   score_hint);
}

/**
 * @brief Calculates the edit operations that turn s1 into s2.
 *
 * @ingroup LCSseq
 * @tparam Sentence1 sequence type with begin() and end()
 * @tparam Sentence2 sequence type with begin() and end()
 * @param s1 first sequence
 * @param s2 second sequence
 * @param score_hint Expected result. Only used to select a faster implementation, never changes the result.
 * Default deactivates this behaviour.
 * @return edit operations required to turn s1 into s2
 */
template <typename Sentence1, typename Sentence2>
Editops lcs_seq_editops(const Sentence1& s1, const Sentence2& s2,
                        size_t score_hint = std::numeric_limits<size_t>::max())
{
    return detail::lcs_seq_editops(detail::make_range(s1), detail::make_range(s2), score_hint);
}

#ifdef RAPIDFUZZ_SIMD
namespace experimental {
template <int MaxLen>
struct MultiLCSseq : public detail::MultiSimilarityBase<MultiLCSseq<MaxLen>, size_t, 0,
                                                        std::numeric_limits<int64_t>::max()> {
private:
    friend detail::MultiSimilarityBase<MultiLCSseq<MaxLen>, size_t, 0, std::numeric_limits<int64_t>::max()>;
    friend detail::MultiNormalizedMetricBase<MultiLCSseq<MaxLen>, size_t>;
    /* calls _similarity, after checking the length skip itself */
    template <int>
    friend struct MultiIndel;

public:
    explicit MultiLCSseq(size_t count) : storage(count)
    {
        str_lens.resize(result_count());
    }

    /**
     * @brief get minimum size required for result vectors passed into
     * - distance
     * - similarity
     * - normalized_distance
     * - normalized_similarity
     *
     * @return minimum vector size
     */
    size_t result_count() const
    {
        return storage.result_count();
    }

    template <typename Sentence1>
    void insert(const Sentence1& s1_)
    {
        insert(detail::to_begin(s1_), detail::to_end(s1_));
    }

    template <typename InputIt1>
    void insert(InputIt1 first1, InputIt1 last1)
    {
        size_t len = static_cast<size_t>(std::distance(first1, last1));
        str_lens[storage.insert(first1, last1)] = len;
        this->track_len(len);
    }

private:
    template <typename InputIt2>
    void _similarity(size_t* scores, size_t score_count, const detail::Range<InputIt2>& s2,
                     size_t score_cutoff = 0) const
    {
        if (score_count < result_count())
            throw std::invalid_argument("scores has to have >= result_count() elements");

        auto scores_ = detail::MutableRange<size_t>(scores, score_count);
        RAPIDFUZZ_IF_CONSTEXPR (MaxLen == 8)
            detail::lcs_simd<uint8_t>(scores_, storage.PM, s2, score_cutoff);
        else RAPIDFUZZ_IF_CONSTEXPR (MaxLen == 16)
            detail::lcs_simd<uint16_t>(scores_, storage.PM, s2, score_cutoff);
        else RAPIDFUZZ_IF_CONSTEXPR (MaxLen == 32)
            detail::lcs_simd<uint32_t>(scores_, storage.PM, s2, score_cutoff);
        else RAPIDFUZZ_IF_CONSTEXPR (MaxLen == 64)
            detail::lcs_simd<uint64_t>(scores_, storage.PM, s2, score_cutoff);
    }

    static size_t length_best_score(size_t len1, size_t len2)
    {
        return std::min(len1, len2);
    }

    static size_t length_maximum(size_t len1, size_t len2)
    {
        return std::max(len1, len2);
    }

    template <typename InputIt2>
    size_t maximum(size_t s1_idx, const detail::Range<InputIt2>& s2) const
    {
        return length_maximum(str_lens[s1_idx], s2.size());
    }

    size_t get_input_count() const noexcept
    {
        return storage.input_count;
    }

    detail::MultiShortPatternStorage<MaxLen> storage;
    std::vector<size_t> str_lens;
};
} /* namespace experimental */
#endif

/**
 * @brief Cached version of the longest common subsequence scorer: stores the preprocessed first sequence, so
 * it can be compared with many sequences faster.
 *
 * Calling the member functions does not modify the object, so an instance can be shared between threads.
 *
 * @ingroup LCSseq
 * @tparam CharT1 character type of the stored sequence
 */
template <typename CharT1>
struct CachedLCSseq
    : detail::CachedSimilarityBase<CachedLCSseq<CharT1>, size_t, 0, std::numeric_limits<int64_t>::max()> {
    /**
     * @brief Overload taking the first sequence as iterator range `[first1, last1)`.
     */
    template <typename InputIt1>
    CachedLCSseq(InputIt1 first1, InputIt1 last1) : s1(first1, last1), PM(detail::make_range(first1, last1))
    {}

    /**
     * @brief Preprocesses the first sequence.
     * @tparam Sentence1 sequence type with begin() and end()
     * @param s1_ sequence that is compared with the sequences passed to the member functions
     */
    template <typename Sentence1>
    explicit CachedLCSseq(const Sentence1& s1_) : CachedLCSseq(detail::to_begin(s1_), detail::to_end(s1_))
    {}

private:
    friend detail::CachedSimilarityBase<CachedLCSseq<CharT1>, size_t, 0, std::numeric_limits<int64_t>::max()>;
    friend detail::CachedNormalizedMetricBase<CachedLCSseq<CharT1>>;

    template <typename InputIt2>
    size_t maximum(const detail::Range<InputIt2>& s2) const
    {
        return std::max(s1.size(), s2.size());
    }

    template <typename InputIt2>
    size_t _similarity(const detail::Range<InputIt2>& s2, size_t score_cutoff, size_t) const
    {
        return detail::lcs_seq_similarity(PM, detail::make_range(s1), s2, score_cutoff);
    }

    std::vector<CharT1> s1;
    detail::BlockPatternMatchVector PM;
};

#ifdef RAPIDFUZZ_DEDUCTION_GUIDES
template <typename Sentence1>
explicit CachedLCSseq(const Sentence1& s1_) -> CachedLCSseq<char_type<Sentence1>>;

template <typename InputIt1>
CachedLCSseq(InputIt1 first1, InputIt1 last1) -> CachedLCSseq<iter_value_t<InputIt1>>;
#endif

} // namespace rapidfuzz

namespace rapidfuzz {
namespace detail {

static inline size_t cutoff_indel_dist_to_lcs_sim(size_t maximum, size_t dist)
{
    return (maximum >= dist) ? ceil_div(maximum - dist, 2) : 0;
}

template <typename InputIt1, typename InputIt2>
size_t indel_distance(const BlockPatternMatchVector& block, const Range<InputIt1>& s1,
                      const Range<InputIt2>& s2, size_t score_cutoff)
{
    size_t maximum = s1.size() + s2.size();
    size_t lcs_cutoff = cutoff_indel_dist_to_lcs_sim(maximum, score_cutoff);
    size_t lcs_sim = lcs_seq_similarity(block, s1, s2, lcs_cutoff);
    size_t dist = maximum - 2 * lcs_sim;
    return (dist <= score_cutoff) ? dist : score_cutoff + 1;
}

template <typename InputIt1, typename InputIt2>
double indel_normalized_distance(const BlockPatternMatchVector& block, const Range<InputIt1>& s1,
                                 const Range<InputIt2>& s2, double score_cutoff)
{
    size_t maximum = s1.size() + s2.size();
    size_t cutoff_distance = cutoff_norm_dist_to_dist<size_t>(maximum, score_cutoff);
    size_t dist = indel_distance(block, s1, s2, cutoff_distance);
    double norm_dist = (maximum) ? static_cast<double>(dist) / static_cast<double>(maximum) : 0.0;
    return (norm_dist <= score_cutoff) ? norm_dist : 1.0;
}

template <typename InputIt1, typename InputIt2>
double indel_normalized_similarity(const BlockPatternMatchVector& block, const Range<InputIt1>& s1,
                                   const Range<InputIt2>& s2, double score_cutoff)
{
    double cutoff_score = cutoff_norm_sim_to_norm_dist(score_cutoff);
    double norm_dist = indel_normalized_distance(block, s1, s2, cutoff_score);
    double norm_sim = 1.0 - norm_dist;
    return (norm_sim >= score_cutoff) ? norm_sim : 0.0;
}

class Indel : public DistanceBase<Indel, size_t, 0, std::numeric_limits<int64_t>::max()> {
    friend DistanceBase<Indel, size_t, 0, std::numeric_limits<int64_t>::max()>;
    friend NormalizedMetricBase<Indel>;

    template <typename InputIt1, typename InputIt2>
    static size_t maximum(const Range<InputIt1>& s1, const Range<InputIt2>& s2)
    {
        return s1.size() + s2.size();
    }

    template <typename InputIt1, typename InputIt2>
    static size_t _distance(const Range<InputIt1>& s1, const Range<InputIt2>& s2, size_t score_cutoff,
                            size_t score_hint)
    {
        size_t maximum = Indel::maximum(s1, s2);
        size_t lcs_cutoff = cutoff_indel_dist_to_lcs_sim(maximum, score_cutoff);
        size_t lcs_hint = cutoff_indel_dist_to_lcs_sim(maximum, score_hint);
        size_t lcs_sim = LCSseq::similarity(s1, s2, lcs_cutoff, lcs_hint);
        size_t dist = maximum - 2 * lcs_sim;
        return (dist <= score_cutoff) ? dist : score_cutoff + 1;
    }
};

} // namespace detail
} // namespace rapidfuzz

#include <limits>

namespace rapidfuzz {

/** @defgroup Indel Indel */

/**
 * @brief Overload taking the sequences as iterator ranges `[first1, last1)` and `[first2, last2)`.
 * @ingroup Indel
 */
template <typename InputIt1, typename InputIt2>
size_t indel_distance(InputIt1 first1, InputIt1 last1, InputIt2 first2, InputIt2 last2,
                      size_t score_cutoff = std::numeric_limits<size_t>::max())
{
    return detail::Indel::distance(first1, last1, first2, last2, score_cutoff, score_cutoff);
}

/**
 * @brief Calculates the Indel distance.
 *
 * @ingroup Indel
 * @tparam Sentence1 sequence type with begin() and end()
 * @tparam Sentence2 sequence type with begin() and end()
 * @param s1 first sequence
 * @param s2 second sequence
 * @param score_cutoff Maximum distance that is of interest. If the distance is larger, `score_cutoff + 1` is
 * returned instead. Default is the maximum value, which deactivates this behaviour.
 * @return distance between s1 and s2
 */
template <typename Sentence1, typename Sentence2>
size_t indel_distance(const Sentence1& s1, const Sentence2& s2,
                      size_t score_cutoff = std::numeric_limits<size_t>::max())
{
    return detail::Indel::distance(s1, s2, score_cutoff, score_cutoff);
}

/**
 * @brief Overload taking the sequences as iterator ranges `[first1, last1)` and `[first2, last2)`.
 * @ingroup Indel
 */
template <typename InputIt1, typename InputIt2>
size_t indel_similarity(InputIt1 first1, InputIt1 last1, InputIt2 first2, InputIt2 last2,
                        size_t score_cutoff = 0.0)
{
    return detail::Indel::similarity(first1, last1, first2, last2, score_cutoff, score_cutoff);
}

/**
 * @brief Calculates the Indel similarity.
 *
 * @ingroup Indel
 * @tparam Sentence1 sequence type with begin() and end()
 * @tparam Sentence2 sequence type with begin() and end()
 * @param s1 first sequence
 * @param s2 second sequence
 * @param score_cutoff Minimum similarity that is of interest. If the similarity is lower, 0 is returned
 * instead. Default is 0, which deactivates this behaviour.
 * @return similarity between s1 and s2
 */
template <typename Sentence1, typename Sentence2>
size_t indel_similarity(const Sentence1& s1, const Sentence2& s2, size_t score_cutoff = 0.0)
{
    return detail::Indel::similarity(s1, s2, score_cutoff, score_cutoff);
}

/**
 * @brief Overload taking the sequences as iterator ranges `[first1, last1)` and `[first2, last2)`.
 * @ingroup Indel
 */
template <typename InputIt1, typename InputIt2>
double indel_normalized_distance(InputIt1 first1, InputIt1 last1, InputIt2 first2, InputIt2 last2,
                                 double score_cutoff = 1.0)
{
    return detail::Indel::normalized_distance(first1, last1, first2, last2, score_cutoff, score_cutoff);
}

/**
 * @brief Calculates the normalized Indel distance as a double between 0.0 (identical) and 1.0 (completely
 * different).
 *
 * @ingroup Indel
 * @tparam Sentence1 sequence type with begin() and end()
 * @tparam Sentence2 sequence type with begin() and end()
 * @param s1 first sequence
 * @param s2 second sequence
 * @param score_cutoff Score threshold as a float between 0 and 1.0. For a distance > score_cutoff 1.0 is
 * returned instead. Default is 1.0, which deactivates this behaviour.
 * @return normalized distance between s1 and s2
 */
template <typename Sentence1, typename Sentence2>
double indel_normalized_distance(const Sentence1& s1, const Sentence2& s2, double score_cutoff = 1.0)
{
    return detail::Indel::normalized_distance(s1, s2, score_cutoff, score_cutoff);
}

/**
 * @brief Overload taking the sequences as iterator ranges `[first1, last1)` and `[first2, last2)`.
 * @ingroup Indel
 */
template <typename InputIt1, typename InputIt2>
double indel_normalized_similarity(InputIt1 first1, InputIt1 last1, InputIt2 first2, InputIt2 last2,
                                   double score_cutoff = 0.0)
{
    return detail::Indel::normalized_similarity(first1, last1, first2, last2, score_cutoff, score_cutoff);
}

/**
 * @brief Calculates the normalized Indel similarity as a double between 0.0 (completely different) and 1.0
 * (identical).
 *
 * @ingroup Indel
 * @tparam Sentence1 sequence type with begin() and end()
 * @tparam Sentence2 sequence type with begin() and end()
 * @param s1 first sequence
 * @param s2 second sequence
 * @param score_cutoff Score threshold as a float between 0 and 1.0. For a similarity < score_cutoff 0.0 is
 * returned instead. Default is 0.0, which deactivates this behaviour.
 * @return normalized similarity between s1 and s2
 */
template <typename Sentence1, typename Sentence2>
double indel_normalized_similarity(const Sentence1& s1, const Sentence2& s2, double score_cutoff = 0.0)
{
    return detail::Indel::normalized_similarity(s1, s2, score_cutoff, score_cutoff);
}

/**
 * @brief Overload taking the sequences as iterator ranges `[first1, last1)` and `[first2, last2)`.
 * @ingroup Indel
 */
template <typename InputIt1, typename InputIt2>
Editops indel_editops(InputIt1 first1, InputIt1 last1, InputIt2 first2, InputIt2 last2,
                      size_t score_hint = std::numeric_limits<size_t>::max())
{
    return lcs_seq_editops(first1, last1, first2, last2, score_hint);
}

/**
 * @brief Calculates the edit operations that turn s1 into s2.
 *
 * @ingroup Indel
 * @tparam Sentence1 sequence type with begin() and end()
 * @tparam Sentence2 sequence type with begin() and end()
 * @param s1 first sequence
 * @param s2 second sequence
 * @param score_hint Expected result. Only used to select a faster implementation, never changes the result.
 * Default deactivates this behaviour.
 * @return edit operations required to turn s1 into s2
 */
template <typename Sentence1, typename Sentence2>
Editops indel_editops(const Sentence1& s1, const Sentence2& s2,
                      size_t score_hint = std::numeric_limits<size_t>::max())
{
    return lcs_seq_editops(s1, s2, score_hint);
}

#ifdef RAPIDFUZZ_SIMD
namespace experimental {
template <int MaxLen>
struct MultiIndel
    : public detail::MultiDistanceBase<MultiIndel<MaxLen>, size_t, 0, std::numeric_limits<int64_t>::max()> {
private:
    friend detail::MultiDistanceBase<MultiIndel<MaxLen>, size_t, 0, std::numeric_limits<int64_t>::max()>;
    friend detail::MultiNormalizedMetricBase<MultiIndel<MaxLen>, size_t>;

public:
    explicit MultiIndel(size_t count) : scorer(count)
    {}

    /**
     * @brief get minimum size required for result vectors passed into
     * - distance
     * - similarity
     * - normalized_distance
     * - normalized_similarity
     *
     * @return minimum vector size
     */
    size_t result_count() const
    {
        return scorer.result_count();
    }

    template <typename Sentence1>
    void insert(const Sentence1& s1_)
    {
        insert(detail::to_begin(s1_), detail::to_end(s1_));
    }

    template <typename InputIt1>
    void insert(InputIt1 first1, InputIt1 last1)
    {
        scorer.insert(first1, last1);
        str_lens.push_back(static_cast<size_t>(std::distance(first1, last1)));
        this->track_len(str_lens.back());
    }

private:
    static size_t length_best_score(size_t len1, size_t len2)
    {
        return (len1 > len2) ? len1 - len2 : len2 - len1;
    }

    static size_t length_maximum(size_t len1, size_t len2)
    {
        return len1 + len2;
    }

    template <typename InputIt2>
    void _distance(size_t* scores, size_t score_count, const detail::Range<InputIt2>& s2,
                   size_t score_cutoff = std::numeric_limits<size_t>::max()) const
    {
        scorer._similarity(scores, score_count, s2);

        for (size_t i = 0; i < get_input_count(); ++i) {
            size_t maximum_ = maximum(i, s2);
            size_t dist = maximum_ - 2 * scores[i];
            scores[i] = (dist <= score_cutoff) ? dist : score_cutoff + 1;
        }
    }

    template <typename InputIt2>
    size_t maximum(size_t s1_idx, const detail::Range<InputIt2>& s2) const
    {
        return length_maximum(str_lens[s1_idx], s2.size());
    }

    size_t get_input_count() const noexcept
    {
        return str_lens.size();
    }

    std::vector<size_t> str_lens;
    MultiLCSseq<MaxLen> scorer;
};
} /* namespace experimental */
#endif

/**
 * @brief Cached version of the Indel scorer: stores the preprocessed first sequence, so it can be compared
 * with many sequences faster.
 *
 * Calling the member functions does not modify the object, so an instance can be shared between threads.
 *
 * @ingroup Indel
 * @tparam CharT1 character type of the stored sequence
 */
template <typename CharT1>
struct CachedIndel
    : public detail::CachedDistanceBase<CachedIndel<CharT1>, size_t, 0, std::numeric_limits<int64_t>::max()> {
    /**
     * @brief Overload taking the first sequence as iterator range `[first1, last1)`.
     */
    template <typename InputIt1>
    CachedIndel(InputIt1 first1, InputIt1 last1)
        : s1_len(static_cast<size_t>(std::distance(first1, last1))), scorer(first1, last1)
    {}

    /**
     * @brief Preprocesses the first sequence.
     * @tparam Sentence1 sequence type with begin() and end()
     * @param s1_ sequence that is compared with the sequences passed to the member functions
     */
    template <typename Sentence1>
    explicit CachedIndel(const Sentence1& s1_) : CachedIndel(detail::to_begin(s1_), detail::to_end(s1_))
    {}

private:
    friend detail::CachedDistanceBase<CachedIndel<CharT1>, size_t, 0, std::numeric_limits<int64_t>::max()>;
    friend detail::CachedNormalizedMetricBase<CachedIndel<CharT1>>;

    template <typename InputIt2>
    size_t maximum(const detail::Range<InputIt2>& s2) const
    {
        return s1_len + s2.size();
    }

    template <typename InputIt2>
    size_t _distance(const detail::Range<InputIt2>& s2, size_t score_cutoff, size_t score_hint) const
    {
        size_t maximum_ = maximum(s2);
        size_t lcs_cutoff = detail::cutoff_indel_dist_to_lcs_sim(maximum_, score_cutoff);
        size_t lcs_cutoff_hint = detail::cutoff_indel_dist_to_lcs_sim(maximum_, score_hint);
        size_t lcs_sim = scorer.similarity(s2, lcs_cutoff, lcs_cutoff_hint);
        size_t dist = maximum_ - 2 * lcs_sim;
        return (dist <= score_cutoff) ? dist : score_cutoff + 1;
    }

    size_t s1_len;
    CachedLCSseq<CharT1> scorer;
};

#ifdef RAPIDFUZZ_DEDUCTION_GUIDES
template <typename Sentence1>
explicit CachedIndel(const Sentence1& s1_) -> CachedIndel<char_type<Sentence1>>;

template <typename InputIt1>
CachedIndel(InputIt1 first1, InputIt1 last1) -> CachedIndel<iter_value_t<InputIt1>>;
#endif

} // namespace rapidfuzz

#include <cstddef>
#include <cstdint>
#include <vector>

namespace rapidfuzz {
namespace detail {

struct FlaggedCharsWord {
    uint64_t P_flag;
    uint64_t T_flag;
};

struct FlaggedCharsMultiword {
    std::vector<uint64_t> P_flag;
    std::vector<uint64_t> T_flag;
};

struct SearchBoundMask {
    size_t words = 0;
    size_t empty_words = 0;
    uint64_t last_mask = 0;
    uint64_t first_mask = 0;
};

static inline double jaro_calculate_similarity(size_t P_len, size_t T_len, size_t CommonChars,
                                               size_t Transpositions)
{
    Transpositions /= 2;
    double Sim = 0;
    Sim += static_cast<double>(CommonChars) / static_cast<double>(P_len);
    Sim += static_cast<double>(CommonChars) / static_cast<double>(T_len);
    Sim += (static_cast<double>(CommonChars) - static_cast<double>(Transpositions)) /
           static_cast<double>(CommonChars);
    return Sim / 3.0;
}

/**
 * @brief filter matches below score_cutoff based on string lengths
 */
static inline bool jaro_length_filter(size_t P_len, size_t T_len, double score_cutoff)
{
    if (!T_len || !P_len) return false;

    double min_len = static_cast<double>(std::min(P_len, T_len));
    double Sim = min_len / static_cast<double>(P_len) + min_len / static_cast<double>(T_len) + 1.0;
    Sim /= 3.0;
    return Sim >= score_cutoff;
}

/**
 * @brief filter matches below score_cutoff based on string lengths and common characters
 */
static inline bool jaro_common_char_filter(size_t P_len, size_t T_len, size_t CommonChars,
                                           double score_cutoff)
{
    if (!CommonChars) return false;

    double Sim = 0;
    Sim += static_cast<double>(CommonChars) / static_cast<double>(P_len);
    Sim += static_cast<double>(CommonChars) / static_cast<double>(T_len);
    Sim += 1.0;
    Sim /= 3.0;
    return Sim >= score_cutoff;
}

static inline size_t count_common_chars(const FlaggedCharsWord& flagged)
{
    return popcount(flagged.P_flag);
}

static inline size_t count_common_chars(const FlaggedCharsMultiword& flagged)
{
    size_t CommonChars = 0;
    if (flagged.P_flag.size() < flagged.T_flag.size()) {
        for (uint64_t flag : flagged.P_flag) {
            CommonChars += popcount(flag);
        }
    }
    else {
        for (uint64_t flag : flagged.T_flag) {
            CommonChars += popcount(flag);
        }
    }
    return CommonChars;
}

template <typename PM_Vec, typename InputIt1, typename InputIt2>
static inline FlaggedCharsWord flag_similar_characters_word(const PM_Vec& PM,
#ifdef NDEBUG
                                                            const Range<InputIt1>&,
#else
                                                            const Range<InputIt1>& P,
#endif
                                                            const Range<InputIt2>& T, size_t Bound)
{
    assert(P.size() <= 64);
    assert(T.size() <= 64);
    assert(Bound > P.size() || P.size() - Bound <= T.size());

    FlaggedCharsWord flagged = {0, 0};

    uint64_t BoundMask = bit_mask_lsb<uint64_t>(Bound + 1);

    size_t j = 0;
    auto T_iter = T.begin();
    for (; j < std::min(Bound, T.size()); ++j, ++T_iter) {
        uint64_t PM_j = PM.get(0, *T_iter) & BoundMask & (~flagged.P_flag);

        flagged.P_flag |= blsi(PM_j);
        flagged.T_flag |= static_cast<uint64_t>(PM_j != 0) << j;

        BoundMask = (BoundMask << 1) | 1;
    }

    for (; j < T.size(); ++j, ++T_iter) {
        uint64_t PM_j = PM.get(0, *T_iter) & BoundMask & (~flagged.P_flag);

        flagged.P_flag |= blsi(PM_j);
        flagged.T_flag |= static_cast<uint64_t>(PM_j != 0) << j;

        BoundMask <<= 1;
    }

    return flagged;
}

/**
 * the words of T_j are read in order, so the row of T_j only has to be fetched again at the start of a group.
 * row_word is the word PM_row points to. 1 byte characters are read using get, which generates better code on
 * gcc
 */
template <typename CharT>
static inline uint64_t jaro_get_word(const BlockPatternMatchVector& PM, CharT T_j, size_t word,
                                     size_t& row_word, const uint64_t*& PM_row)
{
    RAPIDFUZZ_IF_CONSTEXPR (BlockPatternMatchVector::extended_ascii_only<CharT>()) {
        return PM.get(word, T_j);
    }
    else {
        if (word != row_word && word % BlockPatternMatchVector::group_size == 0) {
            PM_row = PM.get_row(word, T_j);
            row_word = word;
        }
        return PM_row[word - row_word];
    }
}

template <typename CharT>
static inline void flag_similar_characters_step(const BlockPatternMatchVector& PM, CharT T_j,
                                                FlaggedCharsMultiword& flagged, size_t j,
                                                SearchBoundMask BoundMask)
{
    size_t j_word = j / 64;
    size_t j_pos = j % 64;
    size_t word = BoundMask.empty_words;
    size_t last_word = word + BoundMask.words;
    size_t row_word = word;
    const uint64_t* PM_row =
        BlockPatternMatchVector::extended_ascii_only<CharT>() ? nullptr : PM.get_row(word, T_j);

    if (BoundMask.words == 1) {
        uint64_t PM_j = jaro_get_word(PM, T_j, word, row_word, PM_row) & BoundMask.last_mask &
                        BoundMask.first_mask & (~flagged.P_flag[word]);

        flagged.P_flag[word] |= blsi(PM_j);
        flagged.T_flag[j_word] |= static_cast<uint64_t>(PM_j != 0) << j_pos;
        return;
    }

    if (BoundMask.first_mask) {
        uint64_t PM_j =
            jaro_get_word(PM, T_j, word, row_word, PM_row) & BoundMask.first_mask & (~flagged.P_flag[word]);

        if (PM_j) {
            flagged.P_flag[word] |= blsi(PM_j);
            flagged.T_flag[j_word] |= 1ull << j_pos;
            return;
        }
        word++;
    }

    /* unroll for better performance on long sequences when access is fast. PM_row stays valid afterwards,
     * since the row of these characters covers all blocks */
    if (T_j >= 0 && T_j < 256) {
        for (; word + 3 < last_word - 1; word += 4) {
            uint64_t PM_j[4];
            unroll<size_t, 4>([&](size_t i) {
                PM_j[i] = PM.get(word + i, static_cast<uint8_t>(T_j)) & (~flagged.P_flag[word + i]);
            });

            if (PM_j[0]) {
                flagged.P_flag[word] |= blsi(PM_j[0]);
                flagged.T_flag[j_word] |= 1ull << j_pos;
                return;
            }
            if (PM_j[1]) {
                flagged.P_flag[word + 1] |= blsi(PM_j[1]);
                flagged.T_flag[j_word] |= 1ull << j_pos;
                return;
            }
            if (PM_j[2]) {
                flagged.P_flag[word + 2] |= blsi(PM_j[2]);
                flagged.T_flag[j_word] |= 1ull << j_pos;
                return;
            }
            if (PM_j[3]) {
                flagged.P_flag[word + 3] |= blsi(PM_j[3]);
                flagged.T_flag[j_word] |= 1ull << j_pos;
                return;
            }
        }
    }

    for (; word < last_word - 1; ++word) {
        uint64_t PM_j = jaro_get_word(PM, T_j, word, row_word, PM_row) & (~flagged.P_flag[word]);

        if (PM_j) {
            flagged.P_flag[word] |= blsi(PM_j);
            flagged.T_flag[j_word] |= 1ull << j_pos;
            return;
        }
    }

    if (BoundMask.last_mask) {
        uint64_t PM_j =
            jaro_get_word(PM, T_j, word, row_word, PM_row) & BoundMask.last_mask & (~flagged.P_flag[word]);

        flagged.P_flag[word] |= blsi(PM_j);
        flagged.T_flag[j_word] |= static_cast<uint64_t>(PM_j != 0) << j_pos;
    }
}

template <typename InputIt1, typename InputIt2>
static inline FlaggedCharsMultiword flag_similar_characters_block(const BlockPatternMatchVector& PM,
                                                                  const Range<InputIt1>& P,
                                                                  const Range<InputIt2>& T, size_t Bound)
{
    assert(P.size() > 64 || T.size() > 64);
    assert(Bound > P.size() || P.size() - Bound <= T.size());
    assert(Bound >= 31);

    FlaggedCharsMultiword flagged;
    flagged.T_flag.resize(ceil_div(T.size(), 64));
    flagged.P_flag.resize(ceil_div(P.size(), 64));

    SearchBoundMask BoundMask;
    size_t start_range = std::min(Bound + 1, P.size());
    BoundMask.words = 1 + start_range / 64;
    BoundMask.empty_words = 0;
    BoundMask.last_mask = (1ull << (start_range % 64)) - 1;
    BoundMask.first_mask = ~UINT64_C(0);

    auto T_iter = T.begin();
    for (size_t j = 0; j < T.size(); ++j, ++T_iter) {
        flag_similar_characters_step(PM, *T_iter, flagged, j, BoundMask);

        if (j + Bound + 1 < P.size()) {
            BoundMask.last_mask = (BoundMask.last_mask << 1) | 1;
            if (j + Bound + 2 < P.size() && BoundMask.last_mask == ~UINT64_C(0)) {
                BoundMask.last_mask = 0;
                BoundMask.words++;
            }
        }

        if (j >= Bound) {
            BoundMask.first_mask <<= 1;
            if (BoundMask.first_mask == 0) {
                BoundMask.first_mask = ~UINT64_C(0);
                BoundMask.words--;
                BoundMask.empty_words++;
            }
        }
    }

    return flagged;
}

template <typename InputIt1, typename InputIt2>
static inline size_t count_transpositions_word(const Range<InputIt1>& P, const Range<InputIt2>& T,
                                               const FlaggedCharsWord& flagged)
{
    uint64_t P_flag = flagged.P_flag;
    uint64_t T_flag = flagged.T_flag;

    size_t Transpositions = 0;
    while (T_flag) {
        Transpositions += P[countr_zero(P_flag)] != T[countr_zero(T_flag)];

        T_flag = blsr(T_flag);
        P_flag = blsr(P_flag);
    }

    return Transpositions;
}

template <typename InputIt1, typename InputIt2>
static inline size_t count_transpositions_block(const Range<InputIt1>& P, const Range<InputIt2>& T,
                                                const FlaggedCharsMultiword& flagged, size_t FlaggedChars)
{
    size_t TextWord = 0;
    size_t PatternWord = 0;
    uint64_t T_flag = flagged.T_flag[TextWord];
    uint64_t P_flag = flagged.P_flag[PatternWord];

    auto T_first = T.begin();
    auto P_first = P.begin();
    size_t Transpositions = 0;
    while (FlaggedChars) {
        while (!T_flag) {
            TextWord++;
            T_first += 64;
            T_flag = flagged.T_flag[TextWord];
        }

        while (!P_flag) {
            PatternWord++;
            P_first += 64;
            P_flag = flagged.P_flag[PatternWord];
        }

        while (T_flag && P_flag) {
            Transpositions += P_first[static_cast<ptrdiff_t>(countr_zero(P_flag))] !=
                              T_first[static_cast<ptrdiff_t>(countr_zero(T_flag))];

            T_flag = blsr(T_flag);
            P_flag = blsr(P_flag);

            FlaggedChars--;
        }
    }

    return Transpositions;
}

// todo cleanup the split between jaro_bounds
/**
 * @brief find bounds
 */
static inline size_t jaro_bounds(size_t P_len, size_t T_len)
{
    /* since jaro uses a sliding window some parts of T/P might never be in
     * range an can be removed ahead of time
     */
    size_t Bound = (T_len > P_len) ? T_len : P_len;
    Bound /= 2;
    if (Bound > 0) Bound--;

    return Bound;
}

/**
 * @brief find bounds and skip out of bound parts of the sequences
 */
template <typename InputIt1, typename InputIt2>
static inline size_t jaro_bounds(Range<InputIt1>& P, Range<InputIt2>& T)
{
    size_t P_len = P.size();
    size_t T_len = T.size();

    // this is currently an early exit condition
    // if this is changed handle this below, so Bound is never below 0
    assert(P_len != 0 || T_len != 0);

    /* since jaro uses a sliding window some parts of T/P might never be in
     * range an can be removed ahead of time
     */
    size_t Bound = 0;
    if (T_len > P_len) {
        Bound = T_len / 2 - 1;
        if (T_len > P_len + Bound) T.remove_suffix(T_len - (P_len + Bound));
    }
    else {
        Bound = P_len / 2 - 1;
        if (P_len > T_len + Bound) P.remove_suffix(P_len - (T_len + Bound));
    }
    return Bound;
}

template <typename InputIt1, typename InputIt2>
static inline double jaro_similarity(Range<InputIt1> P, Range<InputIt2> T, double score_cutoff)
{
    size_t P_len = P.size();
    size_t T_len = T.size();

    if (score_cutoff > 1.0) return 0.0;

    if (!P_len && !T_len) return 1.0;

    /* filter out based on the length difference between the two strings */
    if (!jaro_length_filter(P_len, T_len, score_cutoff)) return 0.0;

    if (P_len == 1 && T_len == 1) return static_cast<double>(P.front() == T.front());

    size_t Bound = jaro_bounds(P, T);

    /* common prefix never includes Transpositions */
    size_t CommonChars = remove_common_prefix(P, T);
    size_t Transpositions = 0;

    if (P.empty() || T.empty()) {
        /* already has correct number of common chars and transpositions */
    }
    else if (P.size() <= 64 && T.size() <= 64) {
        PatternMatchVector PM(P);
        auto flagged = flag_similar_characters_word(PM, P, T, Bound);
        CommonChars += count_common_chars(flagged);

        if (!jaro_common_char_filter(P_len, T_len, CommonChars, score_cutoff)) return 0.0;

        Transpositions = count_transpositions_word(P, T, flagged);
    }
    else {
        BlockPatternMatchVector PM(P);
        auto flagged = flag_similar_characters_block(PM, P, T, Bound);
        size_t FlaggedChars = count_common_chars(flagged);
        CommonChars += FlaggedChars;

        if (!jaro_common_char_filter(P_len, T_len, CommonChars, score_cutoff)) return 0.0;

        Transpositions = count_transpositions_block(P, T, flagged, FlaggedChars);
    }

    double Sim = jaro_calculate_similarity(P_len, T_len, CommonChars, Transpositions);
    return (Sim >= score_cutoff) ? Sim : 0;
}

template <typename InputIt1, typename InputIt2>
static inline double jaro_similarity(const BlockPatternMatchVector& PM, Range<InputIt1> P, Range<InputIt2> T,
                                     double score_cutoff)
{
    size_t P_len = P.size();
    size_t T_len = T.size();

    if (score_cutoff > 1.0) return 0.0;

    if (!P_len && !T_len) return 1.0;

    /* filter out based on the length difference between the two strings */
    if (!jaro_length_filter(P_len, T_len, score_cutoff)) return 0.0;

    if (P_len == 1 && T_len == 1) return static_cast<double>(P[0] == T[0]);

    size_t Bound = jaro_bounds(P, T);

    /* common prefix never includes Transpositions */
    size_t CommonChars = 0;
    size_t Transpositions = 0;

    if (P.empty() || T.empty()) {
        /* already has correct number of common chars and transpositions */
    }
    else if (P.size() <= 64 && T.size() <= 64) {
        auto flagged = flag_similar_characters_word(PM, P, T, Bound);
        CommonChars += count_common_chars(flagged);

        if (!jaro_common_char_filter(P_len, T_len, CommonChars, score_cutoff)) return 0.0;

        Transpositions = count_transpositions_word(P, T, flagged);
    }
    else {
        auto flagged = flag_similar_characters_block(PM, P, T, Bound);
        size_t FlaggedChars = count_common_chars(flagged);
        CommonChars += FlaggedChars;

        if (!jaro_common_char_filter(P_len, T_len, CommonChars, score_cutoff)) return 0.0;

        Transpositions = count_transpositions_block(P, T, flagged, FlaggedChars);
    }

    double Sim = jaro_calculate_similarity(P_len, T_len, CommonChars, Transpositions);
    return (Sim >= score_cutoff) ? Sim : 0;
}

#ifdef RAPIDFUZZ_SIMD

template <typename VecType>
struct JaroSimilaritySimdBounds {
    size_t maxBound = 0;
    VecType boundMaskSize;
    VecType boundMask;
};

template <typename VecType, typename InputIt, int _lto_hack = RAPIDFUZZ_LTO_HACK>
static inline auto jaro_similarity_prepare_bound_short_s2(const VecType* s1_lengths, Range<InputIt>& s2)
#    ifdef RAPIDFUZZ_AVX2
    -> JaroSimilaritySimdBounds<simd_avx2::native_simd<VecType>>
#    elif defined(RAPIDFUZZ_NEON)
    -> JaroSimilaritySimdBounds<simd_neon::native_simd<VecType>>
#    else
    -> JaroSimilaritySimdBounds<simd_sse2::native_simd<VecType>>
#    endif
{
#    ifdef RAPIDFUZZ_AVX2
    using namespace simd_avx2;
#    elif defined(RAPIDFUZZ_NEON)
    using namespace simd_neon;
#    else
    using namespace simd_sse2;
#    endif

#    if !defined(RAPIDFUZZ_AVX2) && !defined(RAPIDFUZZ_NEON)
    static constexpr size_t alignment = native_simd<VecType>::alignment;
#    endif
    static constexpr size_t vec_width = native_simd<VecType>::size;
    assert(s2.size() <= sizeof(VecType) * 8);

    JaroSimilaritySimdBounds<native_simd<VecType>> bounds;

    VecType maxLen = 0;
    // todo permutate + max to find maxLen
    // side-note: we know only the first 8 bit are actually used
    for (size_t i = 0; i < vec_width; ++i)
        if (s1_lengths[i] > maxLen) maxLen = s1_lengths[i];

#    if defined(RAPIDFUZZ_AVX2) || defined(RAPIDFUZZ_NEON)
    native_simd<VecType> zero(VecType(0));
    native_simd<VecType> one(1);

    native_simd<VecType> s1_lengths_simd(s1_lengths);
    native_simd<VecType> s2_length_simd(static_cast<VecType>(s2.size()));

    // we always know that the number does not exceed 64, so we can operate on smaller vectors if this
    // proves to be faster
    native_simd<VecType> boundSizes = max8(s1_lengths_simd, s2_length_simd) >> 1; // divide by two
    // todo there could be faster options since comparisions can be relatively expensive for some vector sizes
    boundSizes -= (boundSizes > zero) & one;

    // this can never overflow even when using larger vectors for shifting here, since in the worst case of
    // 8bit vectors this shifts by (8/2-1)*2=6 bits todo << 1 performs unneeded masking here sllv is pretty
    // expensive for 8 / 16 bit since it has to be emulated maybe there is a better solution
    bounds.boundMaskSize = sllv(one, boundSizes << 1) - one;
    bounds.boundMask = sllv(one, boundSizes + one) - one;
#    else
    alignas(alignment) std::array<VecType, vec_width> boundMaskSize_;
    alignas(alignment) std::array<VecType, vec_width> boundMask_;

    // todo try to find a simd implementation for sse2
    for (size_t i = 0; i < vec_width; ++i) {
        size_t Bound = jaro_bounds(static_cast<size_t>(s1_lengths[i]), s2.size());

        boundMaskSize_[i] = bit_mask_lsb<VecType>(2 * Bound);
        boundMask_[i] = bit_mask_lsb<VecType>(Bound + 1);
    }

    bounds.boundMaskSize = native_simd<VecType>(boundMaskSize_.data());
    bounds.boundMask = native_simd<VecType>(boundMask_.data());
#    endif

    bounds.maxBound = jaro_bounds(static_cast<size_t>(maxLen), s2.size());

    size_t lastRelevantChar = static_cast<size_t>(maxLen) + bounds.maxBound;
    if (s2.size() > lastRelevantChar) s2.remove_suffix(s2.size() - lastRelevantChar);

    return bounds;
}

template <typename VecType, typename InputIt, int _lto_hack = RAPIDFUZZ_LTO_HACK>
static inline auto jaro_similarity_prepare_bound_long_s2(const VecType* s1_lengths, Range<InputIt>& s2)
#    ifdef RAPIDFUZZ_AVX2
    -> JaroSimilaritySimdBounds<simd_avx2::native_simd<VecType>>
#    elif defined(RAPIDFUZZ_NEON)
    -> JaroSimilaritySimdBounds<simd_neon::native_simd<VecType>>
#    else
    -> JaroSimilaritySimdBounds<simd_sse2::native_simd<VecType>>
#    endif
{
#    ifdef RAPIDFUZZ_AVX2
    using namespace simd_avx2;
#    elif defined(RAPIDFUZZ_NEON)
    using namespace simd_neon;
#    else
    using namespace simd_sse2;
#    endif

    static constexpr size_t vec_width = native_simd<VecType>::size;
    assert(s2.size() > sizeof(VecType) * 8);

    JaroSimilaritySimdBounds<native_simd<VecType>> bounds;

    VecType maxLen = 0;
    // todo permutate + max to find maxLen
    // side-note: we know only the first 8 bit are actually used
    for (size_t i = 0; i < vec_width; ++i)
        if (s1_lengths[i] > maxLen) maxLen = s1_lengths[i];

    bounds.maxBound = s2.size() / 2 - 1;
    bounds.boundMaskSize = native_simd<VecType>(bit_mask_lsb<VecType>(2 * bounds.maxBound));
    bounds.boundMask = native_simd<VecType>(bit_mask_lsb<VecType>(bounds.maxBound + 1));

    size_t lastRelevantChar = static_cast<size_t>(maxLen) + bounds.maxBound;
    if (s2.size() > lastRelevantChar) s2.remove_suffix(s2.size() - lastRelevantChar);

    return bounds;
}

template <typename VecType, typename InputIt, int _lto_hack = RAPIDFUZZ_LTO_HACK>
static inline void
jaro_similarity_simd_long_s2(MutableRange<double> scores, const detail::BlockPatternMatchVector& block,
                             const VecType* s1_lengths, Range<InputIt> s2, double score_cutoff) noexcept
{
#    ifdef RAPIDFUZZ_AVX2
    using namespace simd_avx2;
#    elif defined(RAPIDFUZZ_NEON)
    using namespace simd_neon;
#    else
    using namespace simd_sse2;
#    endif

    static constexpr size_t alignment = native_simd<VecType>::alignment;
    static constexpr size_t vec_width = native_simd<VecType>::size;
    static constexpr size_t vecs = native_simd<uint64_t>::size;
    assert(block.size() % vecs == 0);
    assert(s2.size() > sizeof(VecType) * 8);

    struct AlignedAlloc {
        AlignedAlloc(size_t size) : memory(rf_aligned_alloc(native_simd<VecType>::alignment, size))
        {}

        ~AlignedAlloc()
        {
            rf_aligned_free(memory);
        }

        void* memory = nullptr;
    };

    native_simd<VecType> zero(VecType(0));
    native_simd<VecType> one(1);
    size_t result_index = 0;

    size_t s2_block_count = detail::ceil_div(s2.size(), sizeof(VecType) * 8);
    AlignedAlloc memory(2 * s2_block_count * sizeof(native_simd<VecType>));

    native_simd<VecType>* T_flag = static_cast<native_simd<VecType>*>(memory.memory);
    // reuse the same memory since counter is only required in the first half of the algorithm while
    // T_flags is required in the second half
    native_simd<VecType>* counter = static_cast<native_simd<VecType>*>(memory.memory) + s2_block_count;
    VecType* T_flags = static_cast<VecType*>(memory.memory) + s2_block_count * vec_width;

    for (size_t cur_vec = 0; cur_vec < block.size(); cur_vec += vecs) {
        auto s2_cur = s2;
        auto bounds = jaro_similarity_prepare_bound_long_s2(s1_lengths + result_index, s2_cur);

        native_simd<VecType> P_flag(VecType(0));

        std::fill(T_flag, T_flag + detail::ceil_div(s2_cur.size(), sizeof(VecType) * 8),
                  native_simd<VecType>(VecType(0)));
        std::fill(counter, counter + detail::ceil_div(s2_cur.size(), sizeof(VecType) * 8),
                  native_simd<VecType>(VecType(1)));

        // In case s2 is longer than all of the elements in s1_lengths boundMaskSize
        // might have all bits set and therefor the condition ((boundMask <= boundMaskSize) & one)
        // would incorrectly always set the first bit to 1.
        // this is solved by splitting the loop into two parts where after this boundary is reached
        // the first bit inside boundMask is no longer set
        size_t j = 0;
        for (; j < std::min(bounds.maxBound, s2_cur.size()); ++j) {
            native_simd<VecType> X(block.get_row(cur_vec, s2_cur[j]));
            native_simd<VecType> PM_j = andnot(X & bounds.boundMask, P_flag);

            P_flag |= blsi(PM_j);
            size_t T_word_index = j / (sizeof(VecType) * 8);
            T_flag[T_word_index] |= andnot(counter[T_word_index], (PM_j == zero));

            counter[T_word_index] = counter[T_word_index] << 1;
            bounds.boundMask = (bounds.boundMask << 1) | ((bounds.boundMask <= bounds.boundMaskSize) & one);
        }

        for (; j < s2_cur.size(); ++j) {
            native_simd<VecType> X(block.get_row(cur_vec, s2_cur[j]));
            native_simd<VecType> PM_j = andnot(X & bounds.boundMask, P_flag);

            P_flag |= blsi(PM_j);
            size_t T_word_index = j / (sizeof(VecType) * 8);
            T_flag[T_word_index] |= andnot(counter[T_word_index], (PM_j == zero));

            counter[T_word_index] = counter[T_word_index] << 1;
            bounds.boundMask = bounds.boundMask << 1;
        }

        auto counts = popcount(P_flag);
        alignas(alignment) std::array<VecType, vec_width> P_flags;
        P_flag.store(P_flags.data());

        for (size_t i = 0; i < detail::ceil_div(s2_cur.size(), sizeof(VecType) * 8); ++i)
            T_flag[i].store(T_flags + i * vec_width);

        for (size_t i = 0; i < vec_width; ++i) {
            size_t CommonChars = static_cast<size_t>(counts[i]);
            if (!jaro_common_char_filter(static_cast<size_t>(s1_lengths[result_index]), s2.size(),
                                         CommonChars, score_cutoff))
            {
                scores[result_index] = 0.0;
                result_index++;
                continue;
            }

            VecType P_flag_cur = P_flags[i];
            size_t Transpositions = 0;

            static constexpr size_t vecs_per_word = vec_width / vecs;
            size_t cur_block = i / vecs_per_word;
            size_t offset = sizeof(VecType) * 8 * (i % vecs_per_word);

            {
                size_t T_word_index = 0;
                VecType T_flag_cur = T_flags[T_word_index * vec_width + i];
                while (P_flag_cur) {
                    while (!T_flag_cur) {
                        ++T_word_index;
                        T_flag_cur = T_flags[T_word_index * vec_width + i];
                    }

                    VecType PatternFlagMask = blsi(P_flag_cur);

                    uint64_t PM_j =
                        block.get(cur_vec + cur_block,
                                  s2[countr_zero(T_flag_cur) + T_word_index * sizeof(VecType) * 8]);
                    Transpositions += !(PM_j & (static_cast<uint64_t>(PatternFlagMask) << offset));

                    T_flag_cur = blsr(T_flag_cur);
                    P_flag_cur ^= PatternFlagMask;
                }
            }

            double Sim = jaro_calculate_similarity(static_cast<size_t>(s1_lengths[result_index]), s2.size(),
                                                   CommonChars, Transpositions);

            scores[result_index] = (Sim >= score_cutoff) ? Sim : 0;
            result_index++;
        }
    }
}

template <typename VecType, typename InputIt, int _lto_hack = RAPIDFUZZ_LTO_HACK>
static inline void
jaro_similarity_simd_short_s2(MutableRange<double> scores, const detail::BlockPatternMatchVector& block,
                              const VecType* s1_lengths, Range<InputIt> s2, double score_cutoff) noexcept
{
#    ifdef RAPIDFUZZ_AVX2
    using namespace simd_avx2;
#    elif defined(RAPIDFUZZ_NEON)
    using namespace simd_neon;
#    else
    using namespace simd_sse2;
#    endif

    static constexpr size_t alignment = native_simd<VecType>::alignment;
    static constexpr size_t vec_width = native_simd<VecType>::size;
    static constexpr size_t vecs = native_simd<uint64_t>::size;
    assert(block.size() % vecs == 0);
    assert(s2.size() <= sizeof(VecType) * 8);

    native_simd<VecType> zero(VecType(0));
    native_simd<VecType> one(1);
    size_t result_index = 0;

    for (size_t cur_vec = 0; cur_vec < block.size(); cur_vec += vecs) {
        auto s2_cur = s2;
        auto bounds = jaro_similarity_prepare_bound_short_s2(s1_lengths + result_index, s2_cur);

        native_simd<VecType> P_flag(VecType(0));
        native_simd<VecType> T_flag(VecType(0));
        native_simd<VecType> counter(VecType(1));

        // In case s2 is longer than all of the elements in s1_lengths boundMaskSize
        // might have all bits set and therefor the condition ((boundMask <= boundMaskSize) & one)
        // would incorrectly always set the first bit to 1.
        // this is solved by splitting the loop into two parts where after this boundary is reached
        // the first bit inside boundMask is no longer set
        size_t j = 0;
        for (; j < std::min(bounds.maxBound, s2_cur.size()); ++j) {
            native_simd<VecType> X(block.get_row(cur_vec, s2_cur[j]));
            native_simd<VecType> PM_j = andnot(X & bounds.boundMask, P_flag);

            P_flag |= blsi(PM_j);
            T_flag |= andnot(counter, (PM_j == zero));

            counter = counter << 1;
            bounds.boundMask = (bounds.boundMask << 1) | ((bounds.boundMask <= bounds.boundMaskSize) & one);
        }

        for (; j < s2_cur.size(); ++j) {
            native_simd<VecType> X(block.get_row(cur_vec, s2_cur[j]));
            native_simd<VecType> PM_j = andnot(X & bounds.boundMask, P_flag);

            P_flag |= blsi(PM_j);
            T_flag |= andnot(counter, (PM_j == zero));

            counter = counter << 1;
            bounds.boundMask = bounds.boundMask << 1;
        }

        auto counts = popcount(P_flag);
        alignas(alignment) std::array<VecType, vec_width> P_flags;
        P_flag.store(P_flags.data());
        alignas(alignment) std::array<VecType, vec_width> T_flags;
        T_flag.store(T_flags.data());
        for (size_t i = 0; i < vec_width; ++i) {
            size_t CommonChars = static_cast<size_t>(counts[i]);
            if (!jaro_common_char_filter(static_cast<size_t>(s1_lengths[result_index]), s2.size(),
                                         CommonChars, score_cutoff))
            {
                scores[result_index] = 0.0;
                result_index++;
                continue;
            }

            VecType P_flag_cur = P_flags[i];
            VecType T_flag_cur = T_flags[i];
            size_t Transpositions = 0;

            static constexpr size_t vecs_per_word = vec_width / vecs;
            size_t cur_block = i / vecs_per_word;
            size_t offset = sizeof(VecType) * 8 * (i % vecs_per_word);
            while (P_flag_cur) {
                VecType PatternFlagMask = blsi(P_flag_cur);

                uint64_t PM_j = block.get(cur_vec + cur_block, s2[countr_zero(T_flag_cur)]);
                Transpositions += !(PM_j & (static_cast<uint64_t>(PatternFlagMask) << offset));

                T_flag_cur = blsr(T_flag_cur);
                P_flag_cur ^= PatternFlagMask;
            }

            double Sim = jaro_calculate_similarity(static_cast<size_t>(s1_lengths[result_index]), s2.size(),
                                                   CommonChars, Transpositions);

            scores[result_index] = (Sim >= score_cutoff) ? Sim : 0;
            result_index++;
        }
    }
}

template <typename VecType, typename InputIt, int _lto_hack = RAPIDFUZZ_LTO_HACK>
static inline void jaro_similarity_simd(MutableRange<double> scores,
                                        const detail::BlockPatternMatchVector& block,
                                        const VecType* s1_lengths, size_t s1_lengths_size,
                                        const Range<InputIt>& s2, double score_cutoff) noexcept
{
    if (score_cutoff > 1.0) {
        for (size_t i = 0; i < s1_lengths_size; i++)
            scores[i] = 0.0;

        return;
    }

    if (s2.empty()) {
        for (size_t i = 0; i < s1_lengths_size; i++)
            scores[i] = s1_lengths[i] ? 0.0 : 1.0;

        return;
    }

    if (s2.size() > sizeof(VecType) * 8)
        return jaro_similarity_simd_long_s2(scores, block, s1_lengths, s2, score_cutoff);
    else
        return jaro_similarity_simd_short_s2(scores, block, s1_lengths, s2, score_cutoff);
}

#endif /* RAPIDFUZZ_SIMD */

class Jaro : public SimilarityBase<Jaro, double, 0, 1> {
    friend SimilarityBase<Jaro, double, 0, 1>;
    friend NormalizedMetricBase<Jaro>;

    template <typename InputIt1, typename InputIt2>
    static double maximum(const Range<InputIt1>&, const Range<InputIt2>&) noexcept
    {
        return 1.0;
    }

    template <typename InputIt1, typename InputIt2>
    static double _similarity(const Range<InputIt1>& s1, const Range<InputIt2>& s2, double score_cutoff,
                              double)
    {
        return jaro_similarity(s1, s2, score_cutoff);
    }
};

} // namespace detail
} // namespace rapidfuzz

#include <stdlib.h>

namespace rapidfuzz {

/** @defgroup Jaro Jaro */

/**
 * @brief Overload taking the sequences as iterator ranges `[first1, last1)` and `[first2, last2)`.
 * @ingroup Jaro
 */
template <typename InputIt1, typename InputIt2>
double jaro_distance(InputIt1 first1, InputIt1 last1, InputIt2 first2, InputIt2 last2,
                     double score_cutoff = 1.0)
{
    return detail::Jaro::distance(first1, last1, first2, last2, score_cutoff, score_cutoff);
}

/**
 * @brief Calculates the Jaro distance.
 *
 * @ingroup Jaro
 * @tparam Sentence1 sequence type with begin() and end()
 * @tparam Sentence2 sequence type with begin() and end()
 * @param s1 first sequence
 * @param s2 second sequence
 * @param score_cutoff Score threshold as a float between 0 and 1.0. For a distance > score_cutoff 1.0 is
 * returned instead. Default is 1.0, which deactivates this behaviour.
 * @return distance between s1 and s2
 */
template <typename Sentence1, typename Sentence2>
double jaro_distance(const Sentence1& s1, const Sentence2& s2, double score_cutoff = 1.0)
{
    return detail::Jaro::distance(s1, s2, score_cutoff, score_cutoff);
}

/**
 * @brief Overload taking the sequences as iterator ranges `[first1, last1)` and `[first2, last2)`.
 * @ingroup Jaro
 */
template <typename InputIt1, typename InputIt2>
double jaro_similarity(InputIt1 first1, InputIt1 last1, InputIt2 first2, InputIt2 last2,
                       double score_cutoff = 0.0)
{
    return detail::Jaro::similarity(first1, last1, first2, last2, score_cutoff, score_cutoff);
}

/**
 * @brief Calculates the Jaro similarity.
 *
 * @ingroup Jaro
 * @tparam Sentence1 sequence type with begin() and end()
 * @tparam Sentence2 sequence type with begin() and end()
 * @param s1 first sequence
 * @param s2 second sequence
 * @param score_cutoff Score threshold as a float between 0 and 1.0. For a similarity < score_cutoff 0.0 is
 * returned instead. Default is 0.0, which deactivates this behaviour.
 * @return similarity between s1 and s2
 */
template <typename Sentence1, typename Sentence2>
double jaro_similarity(const Sentence1& s1, const Sentence2& s2, double score_cutoff = 0.0)
{
    return detail::Jaro::similarity(s1, s2, score_cutoff, score_cutoff);
}

/**
 * @brief Overload taking the sequences as iterator ranges `[first1, last1)` and `[first2, last2)`.
 * @ingroup Jaro
 */
template <typename InputIt1, typename InputIt2>
double jaro_normalized_distance(InputIt1 first1, InputIt1 last1, InputIt2 first2, InputIt2 last2,
                                double score_cutoff = 1.0)
{
    return detail::Jaro::normalized_distance(first1, last1, first2, last2, score_cutoff, score_cutoff);
}

/**
 * @brief Calculates the normalized Jaro distance as a double between 0.0 (identical) and 1.0 (completely
 * different).
 *
 * @ingroup Jaro
 * @tparam Sentence1 sequence type with begin() and end()
 * @tparam Sentence2 sequence type with begin() and end()
 * @param s1 first sequence
 * @param s2 second sequence
 * @param score_cutoff Score threshold as a float between 0 and 1.0. For a distance > score_cutoff 1.0 is
 * returned instead. Default is 1.0, which deactivates this behaviour.
 * @return normalized distance between s1 and s2
 */
template <typename Sentence1, typename Sentence2>
double jaro_normalized_distance(const Sentence1& s1, const Sentence2& s2, double score_cutoff = 1.0)
{
    return detail::Jaro::normalized_distance(s1, s2, score_cutoff, score_cutoff);
}

/**
 * @brief Overload taking the sequences as iterator ranges `[first1, last1)` and `[first2, last2)`.
 * @ingroup Jaro
 */
template <typename InputIt1, typename InputIt2>
double jaro_normalized_similarity(InputIt1 first1, InputIt1 last1, InputIt2 first2, InputIt2 last2,
                                  double score_cutoff = 0.0)
{
    return detail::Jaro::normalized_similarity(first1, last1, first2, last2, score_cutoff, score_cutoff);
}

/**
 * @brief Calculates the normalized Jaro similarity as a double between 0.0 (completely different) and 1.0
 * (identical).
 *
 * @ingroup Jaro
 * @tparam Sentence1 sequence type with begin() and end()
 * @tparam Sentence2 sequence type with begin() and end()
 * @param s1 first sequence
 * @param s2 second sequence
 * @param score_cutoff Score threshold as a float between 0 and 1.0. For a similarity < score_cutoff 0.0 is
 * returned instead. Default is 0.0, which deactivates this behaviour.
 * @return normalized similarity between s1 and s2
 */
template <typename Sentence1, typename Sentence2>
double jaro_normalized_similarity(const Sentence1& s1, const Sentence2& s2, double score_cutoff = 0.0)
{
    return detail::Jaro::normalized_similarity(s1, s2, score_cutoff, score_cutoff);
}

#ifdef RAPIDFUZZ_SIMD
namespace experimental {
template <int MaxLen>
struct MultiJaro : public detail::MultiSimilarityBase<MultiJaro<MaxLen>, double, 0, 1> {

private:
    friend detail::MultiSimilarityBase<MultiJaro<MaxLen>, double, 0, 1>;
    friend detail::MultiNormalizedMetricBase<MultiJaro<MaxLen>, double>;
    /* calls _similarity, after checking the length skip itself */
    template <int>
    friend struct MultiJaroWinkler;

    static_assert(MaxLen == 8 || MaxLen == 16 || MaxLen == 32 || MaxLen == 64, "incorrect MaxLen used");

    using VecType = typename std::conditional<
        MaxLen == 8, uint8_t,
        typename std::conditional<MaxLen == 16, uint16_t,
                                  typename std::conditional<MaxLen == 32, uint32_t, uint64_t>::type>::type>::
        type;

public:
    explicit MultiJaro(size_t count) : storage(count), str_lens(storage.result_count(), VecType(0))
    {}

    /**
     * @brief get minimum size required for result vectors passed into
     * - distance
     * - similarity
     * - normalized_distance
     * - normalized_similarity
     *
     * @return minimum vector size
     */
    size_t result_count() const
    {
        return storage.result_count();
    }

    template <typename Sentence1>
    void insert(const Sentence1& s1_)
    {
        insert(detail::to_begin(s1_), detail::to_end(s1_));
    }

    template <typename InputIt1>
    void insert(InputIt1 first1, InputIt1 last1)
    {
        size_t len = static_cast<size_t>(std::distance(first1, last1));
        str_lens[storage.insert(first1, last1)] = static_cast<VecType>(len);
        this->track_len(len);
    }

private:
    template <typename InputIt2>
    void _similarity(double* scores, size_t score_count, const detail::Range<InputIt2>& s2,
                     double score_cutoff = 0.0) const
    {
        if (score_count < result_count())
            throw std::invalid_argument("scores has to have >= result_count() elements");

        auto scores_ = detail::MutableRange<double>(scores, score_count);
        detail::jaro_similarity_simd<VecType>(scores_, storage.PM, str_lens.data(), str_lens.size(), s2,
                                              score_cutoff);
    }

    static double length_best_score(size_t len1, size_t len2)
    {
        if (!len2) return len1 ? 0.0 : 1.0;
        if (!len1) return 0.0;
        return detail::jaro_calculate_similarity(len1, len2, std::min(len1, len2), 0);
    }

    static double length_maximum(size_t, size_t)
    {
        return 1.0;
    }

    template <typename InputIt2>
    double maximum(size_t, const detail::Range<InputIt2>&) const
    {
        return 1.0;
    }

    size_t get_input_count() const noexcept
    {
        return storage.input_count;
    }

    detail::MultiShortPatternStorage<MaxLen> storage;
    std::vector<VecType> str_lens;
};

} /* namespace experimental */
#endif /* RAPIDFUZZ_SIMD */

/**
 * @brief Cached version of the Jaro scorer: stores the preprocessed first sequence, so it can be compared
 * with many sequences faster.
 *
 * Calling the member functions does not modify the object, so an instance can be shared between threads.
 *
 * @ingroup Jaro
 * @tparam CharT1 character type of the stored sequence
 */
template <typename CharT1>
struct CachedJaro : public detail::CachedSimilarityBase<CachedJaro<CharT1>, double, 0, 1> {
    /**
     * @brief Overload taking the first sequence as iterator range `[first1, last1)`.
     */
    template <typename InputIt1>
    CachedJaro(InputIt1 first1, InputIt1 last1) : s1(first1, last1), PM(detail::make_range(first1, last1))
    {}

    /**
     * @brief Preprocesses the first sequence.
     * @tparam Sentence1 sequence type with begin() and end()
     * @param s1_ sequence that is compared with the sequences passed to the member functions
     */
    template <typename Sentence1>
    explicit CachedJaro(const Sentence1& s1_) : CachedJaro(detail::to_begin(s1_), detail::to_end(s1_))
    {}

private:
    friend detail::CachedSimilarityBase<CachedJaro<CharT1>, double, 0, 1>;
    friend detail::CachedNormalizedMetricBase<CachedJaro<CharT1>>;

    template <typename InputIt2>
    double maximum(const detail::Range<InputIt2>&) const
    {
        return 1.0;
    }

    template <typename InputIt2>
    double _similarity(const detail::Range<InputIt2>& s2, double score_cutoff, double) const
    {
        return detail::jaro_similarity(PM, detail::make_range(s1), s2, score_cutoff);
    }

    std::vector<CharT1> s1;
    detail::BlockPatternMatchVector PM;
};

#ifdef RAPIDFUZZ_DEDUCTION_GUIDES
template <typename Sentence1>
explicit CachedJaro(const Sentence1& s1_) -> CachedJaro<char_type<Sentence1>>;

template <typename InputIt1>
CachedJaro(InputIt1 first1, InputIt1 last1) -> CachedJaro<iter_value_t<InputIt1>>;
#endif

} // namespace rapidfuzz

#include <limits>

namespace rapidfuzz {
namespace detail {

static inline double jaro_winkler_add_prefix(double Sim, size_t prefix, double prefix_weight)
{
    if (Sim > 0.7) {
        // avoid fma
        double prefix_sim = static_cast<double>(prefix) * prefix_weight;
        double bonus = prefix_sim * (1.0 - Sim);
        Sim += bonus;
        Sim = std::min(Sim, 1.0);
    }
    return Sim;
}

static inline double cutoff_jaro_winkler_to_jaro(double score_cutoff, double prefix_sim)
{
    double jaro_cutoff = (prefix_sim - score_cutoff) / (prefix_sim - 1.0);
    return jaro_cutoff - 3.0 * std::numeric_limits<double>::epsilon() / (1.0 - prefix_sim);
}

template <typename InputIt1, typename InputIt2>
double jaro_winkler_similarity(const Range<InputIt1>& P, const Range<InputIt2>& T, double prefix_weight,
                               double score_cutoff)
{
    size_t P_len = P.size();
    size_t T_len = T.size();
    size_t min_len = std::min(P_len, T_len);
    size_t prefix = 0;
    size_t max_prefix = std::min(min_len, size_t(4));

    for (; prefix < max_prefix; ++prefix)
        if (T[prefix] != P[prefix]) break;

    double jaro_score_cutoff = score_cutoff;
    if (jaro_score_cutoff > 0.7) {
        double prefix_sim = static_cast<double>(prefix) * prefix_weight;

        if (prefix_sim >= 1.0)
            jaro_score_cutoff = 0.7;
        else
            jaro_score_cutoff = std::max(0.7, cutoff_jaro_winkler_to_jaro(jaro_score_cutoff, prefix_sim));
    }

    double Sim = jaro_similarity(P, T, jaro_score_cutoff);
    Sim = jaro_winkler_add_prefix(Sim, prefix, prefix_weight);

    return (Sim >= score_cutoff) ? Sim : 0;
}

template <typename InputIt1, typename InputIt2>
double jaro_winkler_similarity(const BlockPatternMatchVector& PM, const Range<InputIt1>& P,
                               const Range<InputIt2>& T, double prefix_weight, double score_cutoff)
{
    size_t P_len = P.size();
    size_t T_len = T.size();
    size_t min_len = std::min(P_len, T_len);
    size_t prefix = 0;
    size_t max_prefix = std::min(min_len, size_t(4));

    for (; prefix < max_prefix; ++prefix)
        if (T[prefix] != P[prefix]) break;

    double jaro_score_cutoff = score_cutoff;
    if (jaro_score_cutoff > 0.7) {
        double prefix_sim = static_cast<double>(prefix) * prefix_weight;

        if (prefix_sim >= 1.0)
            jaro_score_cutoff = 0.7;
        else
            jaro_score_cutoff = std::max(0.7, cutoff_jaro_winkler_to_jaro(jaro_score_cutoff, prefix_sim));
    }

    double Sim = jaro_similarity(PM, P, T, jaro_score_cutoff);
    Sim = jaro_winkler_add_prefix(Sim, prefix, prefix_weight);

    return (Sim >= score_cutoff) ? Sim : 0;
}

class JaroWinkler : public SimilarityBase<JaroWinkler, double, 0, 1, double> {
    friend SimilarityBase<JaroWinkler, double, 0, 1, double>;
    friend NormalizedMetricBase<JaroWinkler, double>;

    template <typename InputIt1, typename InputIt2>
    static double maximum(const Range<InputIt1>&, const Range<InputIt2>&, double) noexcept
    {
        return 1.0;
    }

    template <typename InputIt1, typename InputIt2>
    static double _similarity(const Range<InputIt1>& s1, const Range<InputIt2>& s2, double prefix_weight,
                              double score_cutoff, double)
    {
        return jaro_winkler_similarity(s1, s2, prefix_weight, score_cutoff);
    }
};

} // namespace detail
} // namespace rapidfuzz

namespace rapidfuzz {

/** @defgroup JaroWinkler JaroWinkler */

/**
 * @brief Overload taking the sequences as iterator ranges `[first1, last1)` and `[first2, last2)`.
 * @ingroup JaroWinkler
 */
template <typename InputIt1, typename InputIt2,
          typename = rapidfuzz::rf_enable_if_t<!std::is_same<InputIt2, double>::value>>
double jaro_winkler_distance(InputIt1 first1, InputIt1 last1, InputIt2 first2, InputIt2 last2,
                             double prefix_weight = 0.1, double score_cutoff = 1.0)
{
    return detail::JaroWinkler::distance(first1, last1, first2, last2, prefix_weight, score_cutoff,
                                         score_cutoff);
}

/**
 * @brief Calculates the Jaro-Winkler distance.
 *
 * @ingroup JaroWinkler
 * @tparam Sentence1 sequence type with begin() and end()
 * @tparam Sentence2 sequence type with begin() and end()
 * @param s1 first sequence
 * @param s2 second sequence
 * @param prefix_weight Weight of the common prefix. Has to be between 0 and 1. Default is 0.1.
 * @param score_cutoff Score threshold as a float between 0 and 1.0. For a distance > score_cutoff 1.0 is
 * returned instead. Default is 1.0, which deactivates this behaviour.
 * @return distance between s1 and s2
 */
template <typename Sentence1, typename Sentence2>
double jaro_winkler_distance(const Sentence1& s1, const Sentence2& s2, double prefix_weight = 0.1,
                             double score_cutoff = 1.0)
{
    return detail::JaroWinkler::distance(s1, s2, prefix_weight, score_cutoff, score_cutoff);
}

/**
 * @brief Overload taking the sequences as iterator ranges `[first1, last1)` and `[first2, last2)`.
 * @ingroup JaroWinkler
 */
template <typename InputIt1, typename InputIt2,
          typename = rapidfuzz::rf_enable_if_t<!std::is_same<InputIt2, double>::value>>
double jaro_winkler_similarity(InputIt1 first1, InputIt1 last1, InputIt2 first2, InputIt2 last2,
                               double prefix_weight = 0.1, double score_cutoff = 0.0)
{
    return detail::JaroWinkler::similarity(first1, last1, first2, last2, prefix_weight, score_cutoff,
                                           score_cutoff);
}

/**
 * @brief Calculates the Jaro-Winkler similarity.
 *
 * @ingroup JaroWinkler
 * @tparam Sentence1 sequence type with begin() and end()
 * @tparam Sentence2 sequence type with begin() and end()
 * @param s1 first sequence
 * @param s2 second sequence
 * @param prefix_weight Weight of the common prefix. Has to be between 0 and 1. Default is 0.1.
 * @param score_cutoff Score threshold as a float between 0 and 1.0. For a similarity < score_cutoff 0.0 is
 * returned instead. Default is 0.0, which deactivates this behaviour.
 * @return similarity between s1 and s2
 */
template <typename Sentence1, typename Sentence2>
double jaro_winkler_similarity(const Sentence1& s1, const Sentence2& s2, double prefix_weight = 0.1,
                               double score_cutoff = 0.0)
{
    return detail::JaroWinkler::similarity(s1, s2, prefix_weight, score_cutoff, score_cutoff);
}

/**
 * @brief Overload taking the sequences as iterator ranges `[first1, last1)` and `[first2, last2)`.
 * @ingroup JaroWinkler
 */
template <typename InputIt1, typename InputIt2,
          typename = rapidfuzz::rf_enable_if_t<!std::is_same<InputIt2, double>::value>>
double jaro_winkler_normalized_distance(InputIt1 first1, InputIt1 last1, InputIt2 first2, InputIt2 last2,
                                        double prefix_weight = 0.1, double score_cutoff = 1.0)
{
    return detail::JaroWinkler::normalized_distance(first1, last1, first2, last2, prefix_weight, score_cutoff,
                                                    score_cutoff);
}

/**
 * @brief Calculates the normalized Jaro-Winkler distance as a double between 0.0 (identical) and 1.0
 * (completely different).
 *
 * @ingroup JaroWinkler
 * @tparam Sentence1 sequence type with begin() and end()
 * @tparam Sentence2 sequence type with begin() and end()
 * @param s1 first sequence
 * @param s2 second sequence
 * @param prefix_weight Weight of the common prefix. Has to be between 0 and 1. Default is 0.1.
 * @param score_cutoff Score threshold as a float between 0 and 1.0. For a distance > score_cutoff 1.0 is
 * returned instead. Default is 1.0, which deactivates this behaviour.
 * @return normalized distance between s1 and s2
 */
template <typename Sentence1, typename Sentence2>
double jaro_winkler_normalized_distance(const Sentence1& s1, const Sentence2& s2, double prefix_weight = 0.1,
                                        double score_cutoff = 1.0)
{
    return detail::JaroWinkler::normalized_distance(s1, s2, prefix_weight, score_cutoff, score_cutoff);
}

/**
 * @brief Overload taking the sequences as iterator ranges `[first1, last1)` and `[first2, last2)`.
 * @ingroup JaroWinkler
 */
template <typename InputIt1, typename InputIt2,
          typename = rapidfuzz::rf_enable_if_t<!std::is_same<InputIt2, double>::value>>
double jaro_winkler_normalized_similarity(InputIt1 first1, InputIt1 last1, InputIt2 first2, InputIt2 last2,
                                          double prefix_weight = 0.1, double score_cutoff = 0.0)
{
    return detail::JaroWinkler::normalized_similarity(first1, last1, first2, last2, prefix_weight,
                                                      score_cutoff, score_cutoff);
}

/**
 * @brief Calculates the normalized Jaro-Winkler similarity as a double between 0.0 (completely different)
 * and 1.0 (identical).
 *
 * @ingroup JaroWinkler
 * @tparam Sentence1 sequence type with begin() and end()
 * @tparam Sentence2 sequence type with begin() and end()
 * @param s1 first sequence
 * @param s2 second sequence
 * @param prefix_weight Weight of the common prefix. Has to be between 0 and 1. Default is 0.1.
 * @param score_cutoff Score threshold as a float between 0 and 1.0. For a similarity < score_cutoff 0.0 is
 * returned instead. Default is 0.0, which deactivates this behaviour.
 * @return normalized similarity between s1 and s2
 */
template <typename Sentence1, typename Sentence2>
double jaro_winkler_normalized_similarity(const Sentence1& s1, const Sentence2& s2,
                                          double prefix_weight = 0.1, double score_cutoff = 0.0)
{
    return detail::JaroWinkler::normalized_similarity(s1, s2, prefix_weight, score_cutoff, score_cutoff);
}

#ifdef RAPIDFUZZ_SIMD
namespace experimental {
template <int MaxLen>
struct MultiJaroWinkler : public detail::MultiSimilarityBase<MultiJaroWinkler<MaxLen>, double, 0, 1> {

private:
    friend detail::MultiSimilarityBase<MultiJaroWinkler<MaxLen>, double, 0, 1>;
    friend detail::MultiNormalizedMetricBase<MultiJaroWinkler<MaxLen>, double>;

public:
    explicit MultiJaroWinkler(size_t count, double prefix_weight_ = 0.1)
        : scorer(count), prefix_weight(prefix_weight_)
    {}

    /**
     * @brief get minimum size required for result vectors passed into
     * - distance
     * - similarity
     * - normalized_distance
     * - normalized_similarity
     *
     * @return minimum vector size
     */
    size_t result_count() const
    {
        return scorer.result_count();
    }

    template <typename Sentence1>
    void insert(const Sentence1& s1_)
    {
        insert(detail::to_begin(s1_), detail::to_end(s1_));
    }

    template <typename InputIt1>
    void insert(InputIt1 first1, InputIt1 last1)
    {
        scorer.insert(first1, last1);
        size_t len = static_cast<size_t>(std::distance(first1, last1));
        std::array<uint64_t, 4> prefix;
        for (size_t i = 0; i < std::min(len, size_t(4)); ++i)
            prefix[i] = static_cast<uint64_t>(first1[static_cast<ptrdiff_t>(i)]);

        str_lens.push_back(len);
        prefixes.push_back(prefix);
        this->track_len(len);
    }

private:
    template <typename InputIt2>
    void _similarity(double* scores, size_t score_count, const detail::Range<InputIt2>& s2,
                     double score_cutoff = 0.0) const
    {
        if (score_count < result_count())
            throw std::invalid_argument("scores has to have >= result_count() elements");

        scorer._similarity(scores, score_count, s2, std::min(0.7, score_cutoff));

        for (size_t i = 0; i < get_input_count(); ++i) {
            if (scores[i] > 0.7) {
                size_t min_length = std::min(s2.size(), str_lens[i]);
                size_t max_prefix = std::min(min_length, size_t(4));
                size_t prefix = 0;
                for (; prefix < max_prefix; ++prefix)
                    if (static_cast<uint64_t>(s2[prefix]) != prefixes[i][prefix]) break;

                scores[i] = detail::jaro_winkler_add_prefix(scores[i], prefix, prefix_weight);
            }

            if (scores[i] < score_cutoff) scores[i] = 0.0;
        }
    }

    double length_best_score(size_t len1, size_t len2) const
    {
        double sim = MultiJaro<MaxLen>::length_best_score(len1, len2);
        size_t prefix = std::min(std::min(len1, len2), size_t(4));
        return std::nextafter(detail::jaro_winkler_add_prefix(sim, prefix, prefix_weight), 2.0);
    }

    static double length_maximum(size_t, size_t)
    {
        return 1.0;
    }

    template <typename InputIt2>
    double maximum(size_t, const detail::Range<InputIt2>&) const
    {
        return 1.0;
    }

    size_t get_input_count() const noexcept
    {
        return str_lens.size();
    }

    std::vector<size_t> str_lens;
    // todo this could lead to incorrect results when comparing uint64_t with int64_t
    std::vector<std::array<uint64_t, 4>> prefixes;
    MultiJaro<MaxLen> scorer;
    double prefix_weight;
};

} /* namespace experimental */
#endif /* RAPIDFUZZ_SIMD */

/**
 * @brief Cached version of the Jaro-Winkler scorer: stores the preprocessed first sequence, so it can be
 * compared with many sequences faster.
 *
 * Calling the member functions does not modify the object, so an instance can be shared between threads.
 *
 * @ingroup JaroWinkler
 * @tparam CharT1 character type of the stored sequence
 */
template <typename CharT1>
struct CachedJaroWinkler : public detail::CachedSimilarityBase<CachedJaroWinkler<CharT1>, double, 0, 1> {
    /**
     * @brief Overload taking the first sequence as iterator range `[first1, last1)`.
     */
    template <typename InputIt1>
    CachedJaroWinkler(InputIt1 first1, InputIt1 last1, double _prefix_weight = 0.1)
        : prefix_weight(_prefix_weight), s1(first1, last1), PM(detail::make_range(first1, last1))
    {}

    /**
     * @brief Preprocesses the first sequence.
     * @tparam Sentence1 sequence type with begin() and end()
     * @param s1_ sequence that is compared with the sequences passed to the member functions
     * @param _prefix_weight Weight of the common prefix. Has to be between 0 and 1. Default is 0.1.
     */
    template <typename Sentence1>
    explicit CachedJaroWinkler(const Sentence1& s1_, double _prefix_weight = 0.1)
        : CachedJaroWinkler(detail::to_begin(s1_), detail::to_end(s1_), _prefix_weight)
    {}

private:
    friend detail::CachedSimilarityBase<CachedJaroWinkler<CharT1>, double, 0, 1>;
    friend detail::CachedNormalizedMetricBase<CachedJaroWinkler<CharT1>>;

    template <typename InputIt2>
    double maximum(const detail::Range<InputIt2>&) const
    {
        return 1.0;
    }

    template <typename InputIt2>
    double _similarity(const detail::Range<InputIt2>& s2, double score_cutoff, double) const
    {
        return detail::jaro_winkler_similarity(PM, detail::make_range(s1), s2, prefix_weight, score_cutoff);
    }

    double prefix_weight;
    std::vector<CharT1> s1;
    detail::BlockPatternMatchVector PM;
};

#ifdef RAPIDFUZZ_DEDUCTION_GUIDES
template <typename Sentence1>
explicit CachedJaroWinkler(const Sentence1& s1_, double _prefix_weight = 0.1)
    -> CachedJaroWinkler<char_type<Sentence1>>;

template <typename InputIt1>
CachedJaroWinkler(InputIt1 first1, InputIt1 last1, double _prefix_weight = 0.1)
    -> CachedJaroWinkler<iter_value_t<InputIt1>>;
#endif

} // namespace rapidfuzz

#include <algorithm>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <type_traits>
#include <vector>

#ifdef RAPIDFUZZ_SIMD

namespace rapidfuzz {
namespace detail {

template <typename T>
struct SmallBandSimd {
#    ifdef RAPIDFUZZ_AVX2
    using type = simd_avx2::native_simd<T>;
#    elif defined(RAPIDFUZZ_NEON)
    using type = simd_neon::native_simd<T>;
#    else
    using type = simd_sse2::native_simd<T>;
#    endif
};

template <typename T>
struct SmallBandBatch {
    const BlockPatternMatchVector* PM;
    size_t word_base;
    /* len modulo 2^W and an all ones mask of strings with more than max_cutoff characters, otherwise 0 */
    const T* lens;
    const T* regular;
    /* len and 1 << (len - 1) of strings with at most max_cutoff characters, otherwise 0 */
    const T* short_lens;
    const T* short_masks;
    /* length of every string of the batch */
    const size_t* str_lens;
    size_t min_len;
    size_t max_len;
    bool has_regular;
    bool has_short;
};

/**
 * @brief bitvectors of strings for the small band algorithm with lanes of type T, which supports score
 * cutoffs up to (W - 2) / 2 (3 for uint8_t, 7 for uint16_t, 15 for uint32_t), since the band has to fit into
 * a lane.
 *
 * Uses the layout of MultiShortPatternStorage with MaxLen = W, with one register per W characters of a
 * string. The first register of every string is empty.
 *
 * Strings are processed in batches of batch_size strings.
 */
template <typename T>
struct MultiSmallBandStorage {
    static_assert(std::is_unsigned<T>::value && sizeof(T) <= 8, "T has to be an unsigned integer type");

    using Simd = typename SmallBandSimd<T>::type;

    static constexpr int W = static_cast<int>(8 * sizeof(T));
    static constexpr size_t max_cutoff = static_cast<size_t>((W - 2) / 2);
    static constexpr size_t batch_size = static_cast<size_t>(Simd::size);
    static constexpr size_t words_per_vec = batch_size * sizeof(T) / 8;

    /**
     * @param count number of strings, that are going to be inserted
     * @param max_len length of the longest string, that is going to be inserted
     */
    MultiSmallBandStorage(size_t count, size_t max_len)
        : input_count(count),
          pos(0),
          longest_len(max_len),
          blocks(ceil_div(max_len, static_cast<size_t>(W)) + 3),
          PM(ceil_div(count, batch_size) * blocks * words_per_vec * 64),
          str_lens(result_count(), 0),
          lens(result_count(), 0),
          regular(result_count(), 0),
          short_lens(result_count(), 0),
          short_masks(result_count(), 0),
          min_lens(batch_count(), 0),
          max_lens(batch_count(), 0),
          has_regular(batch_count(), 0),
          has_short(batch_count(), 0)
    {}

    /* number of results, which are written (multiple of batch_size) */
    size_t result_count() const
    {
        return batch_count() * batch_size;
    }

    size_t batch_count() const
    {
        return ceil_div(input_count, batch_size);
    }

    template <typename InputIt1>
    void insert(InputIt1 first1, InputIt1 last1)
    {
        const size_t len = static_cast<size_t>(std::distance(first1, last1));
        if (pos >= input_count) throw std::invalid_argument("out of bounds insert");
        if (len > longest_len) throw std::invalid_argument("string longer than longest_len");

        const size_t batch = pos / batch_size;
        const size_t lane = pos % batch_size;
        str_lens[pos] = len;

        for (size_t i = 0; first1 != last1; ++first1, ++i) {
            const size_t word = (batch * blocks + i / W + 1) * words_per_vec + (lane * W) / 64;
            PM.insert(word, *first1, static_cast<int>((lane * W) % 64 + i % W));
        }

        pos++;
        if (lane + 1 == batch_size || pos == input_count) finish_batch(batch);
    }

    /* calls kernel(scores + b * batch_size, batch) for every batch */
    template <typename Func>
    void for_each_batch(size_t* scores, Func&& kernel) const
    {
        for (size_t b = 0; b < batch_count(); ++b)
            kernel(scores + b * batch_size, batch(b));
    }

    SmallBandBatch<T> batch(size_t b) const noexcept
    {
        const size_t first = b * batch_size;
        return SmallBandBatch<T>{&PM,
                                 b * blocks * words_per_vec,
                                 &lens[first],
                                 &regular[first],
                                 &short_lens[first],
                                 &short_masks[first],
                                 &str_lens[first],
                                 min_lens[b],
                                 max_lens[b],
                                 has_regular[b] != 0,
                                 has_short[b] != 0};
    }

    size_t input_count;
    size_t pos;
    size_t longest_len;
    size_t blocks;
    BlockPatternMatchVector PM;
    std::vector<size_t> str_lens;

private:
    void finish_batch(size_t b)
    {
        const size_t begin = b * batch_size;
        const size_t end = std::min(pos, begin + batch_size);

        size_t min_len = std::numeric_limits<size_t>::max();
        size_t max_len = 0;
        for (size_t t = begin; t < end; ++t) {
            if (str_lens[t] <= max_cutoff) continue;
            min_len = std::min(min_len, str_lens[t]);
            max_len = std::max(max_len, str_lens[t]);
        }

        for (size_t t = begin; t < end; ++t) {
            const size_t len = str_lens[t];
            if (len > max_cutoff) {
                lens[t] = static_cast<T>(len);
                regular[t] = static_cast<T>(~static_cast<T>(0));
                has_regular[b] = 1;
            }
            else {
                short_lens[t] = static_cast<T>(len);
                short_masks[t] = len ? static_cast<T>(UINT64_C(1) << (len - 1)) : static_cast<T>(0);
                has_short[b] = 1;
            }
        }
        min_lens[b] = min_len;
        max_lens[b] = max_len;
    }

    std::vector<T> lens;
    std::vector<T> regular;
    std::vector<T> short_lens;
    std::vector<T> short_masks;
    std::vector<size_t> min_lens;
    std::vector<size_t> max_lens;
    std::vector<uint8_t> has_regular;
    std::vector<uint8_t> has_short;
};

} // namespace detail
} // namespace rapidfuzz

#endif /* RAPIDFUZZ_SIMD */

#include <cstddef>
#include <cstdint>
#include <limits>
#include <sys/types.h>

namespace rapidfuzz {
namespace detail {

struct LevenshteinRow {
    uint64_t VP;
    uint64_t VN;

    LevenshteinRow() : VP(~UINT64_C(0)), VN(0)
    {}

    LevenshteinRow(uint64_t VP_, uint64_t VN_) : VP(VP_), VN(VN_)
    {}
};

template <bool RecordMatrix, bool RecordBitRow>
struct LevenshteinResult;

template <>
struct LevenshteinResult<true, false> {
    ShiftedBitMatrix<uint64_t> VP;
    ShiftedBitMatrix<uint64_t> VN;

    size_t dist;
};

template <>
struct LevenshteinResult<false, true> {
    size_t first_block;
    size_t last_block;
    size_t prev_score;
    std::vector<LevenshteinRow> vecs;

    size_t dist;
};

template <>
struct LevenshteinResult<false, false> {
    size_t dist;
};

template <bool RecordMatrix, bool RecordBitRow>
LevenshteinResult<true, false>& getMatrixRef(LevenshteinResult<RecordMatrix, RecordBitRow>& res)
{
#if RAPIDFUZZ_IF_CONSTEXPR_AVAILABLE
    return res;
#else
    // this is a hack since the compiler doesn't know early enough that
    // this is never called when the types differ.
    // On C++17 this properly uses if constexpr
    assert(RecordMatrix);
    return reinterpret_cast<LevenshteinResult<true, false>&>(res);
#endif
}

template <bool RecordMatrix, bool RecordBitRow>
LevenshteinResult<false, true>& getBitRowRef(LevenshteinResult<RecordMatrix, RecordBitRow>& res)
{
#if RAPIDFUZZ_IF_CONSTEXPR_AVAILABLE
    return res;
#else
    // this is a hack since the compiler doesn't know early enough that
    // this is never called when the types differ.
    // On C++17 this properly uses if constexpr
    assert(RecordBitRow);
    return reinterpret_cast<LevenshteinResult<false, true>&>(res);
#endif
}

/*
 * When replace_cost >= insert_cost + delete_cost a substitution can always be replaced by a
 * deletion + insertion, so the distance only depends on the length of the LCS:
 *   dist = delete_cost * (len1 - lcs) + insert_cost * (len2 - lcs)
 */
static inline size_t levenshtein_no_replace_lcs_cutoff(size_t len1, size_t len2,
                                                       LevenshteinWeightTable weights, size_t score_cutoff)
{
    size_t max_dist = len1 * weights.delete_cost + len2 * weights.insert_cost;
    /* dist = max_dist - lcs * (insert_cost + delete_cost) <= score_cutoff */
    return (max_dist > score_cutoff)
               ? ceil_div(max_dist - score_cutoff, weights.insert_cost + weights.delete_cost)
               : 0;
}

static inline size_t levenshtein_no_replace_dist(size_t len1, size_t len2, size_t lcs_sim,
                                                 LevenshteinWeightTable weights, size_t score_cutoff)
{
    size_t dist = len1 * weights.delete_cost + len2 * weights.insert_cost -
                  lcs_sim * (weights.insert_cost + weights.delete_cost);
    return (dist <= score_cutoff) ? dist : score_cutoff + 1;
}

/**
 * @brief calculates the maximum possible Levenshtein distance based on
 * string lengths and weights
 */
static inline size_t levenshtein_maximum(size_t len1, size_t len2, LevenshteinWeightTable weights)
{
    size_t max_dist = len1 * weights.delete_cost + len2 * weights.insert_cost;

    if (len1 >= len2)
        max_dist = std::min(max_dist, len2 * weights.replace_cost + (len1 - len2) * weights.delete_cost);
    else
        max_dist = std::min(max_dist, len1 * weights.replace_cost + (len2 - len1) * weights.insert_cost);

    return max_dist;
}

/**
 * @brief calculates the minimal possible Levenshtein distance based on
 * string lengths and weights
 */
template <typename InputIt1, typename InputIt2>
size_t levenshtein_min_distance(const Range<InputIt1>& s1, const Range<InputIt2>& s2,
                                LevenshteinWeightTable weights)
{
    if (s1.size() > s2.size())
        return (s1.size() - s2.size()) * weights.delete_cost;
    else
        return (s2.size() - s1.size()) * weights.insert_cost;
}

/**
 * Wagner-Fischer restricted to the diagonals (i - j) that can still lead to a distance <= max.
 * Reaching diagonal +t requires >= t deletions and t - (n - m) insertions, diagonal -t requires
 * >= t insertions and t + (n - m) deletions, which bounds the band depending on max.
 */
template <typename InputIt1, typename InputIt2>
size_t generalized_levenshtein_wagner_fischer(const Range<InputIt1>& s1, const Range<InputIt2>& s2,
                                              LevenshteinWeightTable weights, size_t max)
{
    const size_t len1 = s1.size();
    const size_t len2 = s2.size();
    const size_t ins = weights.insert_cost;
    const size_t del = weights.delete_cost;
    const size_t rep = weights.replace_cost;

    /* the distance can never exceed the maximum, which keeps the calculations below from overflowing */
    max = std::min(max, levenshtein_maximum(len1, len2, weights));
    if (levenshtein_min_distance(s1, s2, weights) > max) return max + 1;

    /* maximum number of diagonals above/below the main diagonal that are relevant */
    size_t band_up = len1;
    size_t band_down = len2;
    if (ins + del != 0) {
        size_t up;
        size_t down;
        if (len1 >= len2) {
            up = (max + (len1 - len2) * ins) / (ins + del);
            down = (max - (len1 - len2) * del) / (ins + del);
        }
        else {
            up = (max - (len2 - len1) * ins) / (ins + del);
            down = (max + (len2 - len1) * del) / (ins + del);
        }
        band_up = std::min(band_up, up);
        band_down = std::min(band_down, down);
    }

    /* cells outside of the band are treated as unreachable */
    const size_t inf = std::numeric_limits<size_t>::max() / 4;
    std::vector<size_t> cache(len1 + 1, inf);
    for (size_t i = 0; i <= std::min(len1, band_up); ++i)
        cache[i] = i * del;

    size_t row = 0;
    for (const auto& ch2 : s2) {
        ++row;
        size_t lo = (row > band_down) ? row - band_down : 0;
        size_t hi = std::min(len1, row + band_up);

        size_t diag;
        size_t left;
        size_t i = lo;
        if (lo == 0) {
            diag = cache[0];
            cache[0] += ins;
            left = cache[0];
            i = 1;
        }
        else {
            diag = cache[lo - 1];
            left = inf;
        }

        if (i > hi) continue;
        auto it1 = s1.begin();
        std::advance(it1, static_cast<ptrdiff_t>(i - 1));
        for (; i <= hi; ++i, ++it1) {
            size_t up = cache[i];
            size_t cur = diag;
            if (*it1 != ch2) cur = std::min({left + del, up + ins, diag + rep});
            diag = up;
            cache[i] = cur;
            left = cur;
        }
    }

    size_t dist = cache.back();
    return (dist <= max) ? dist : max + 1;
}

template <typename InputIt1, typename InputIt2>
size_t generalized_levenshtein_distance(Range<InputIt1> s1, Range<InputIt2> s2,
                                        LevenshteinWeightTable weights, size_t max)
{
    size_t min_edits = levenshtein_min_distance(s1, s2, weights);
    if (min_edits > max) return max + 1;

    /* common affix does not effect Levenshtein distance */
    remove_common_affix(s1, s2);

    return generalized_levenshtein_wagner_fischer(s1, s2, weights, max);
}

/*
 * An encoded mbleven model table.
 *
 * Each 8-bit integer represents an edit sequence, with using two
 * bits for a single operation.
 *
 * Each Row of 8 integers represent all possible combinations
 * of edit sequences for a gived maximum edit distance and length
 * difference between the two strings, that is below the maximum
 * edit distance
 *
 *   01 = DELETE, 10 = INSERT, 11 = SUBSTITUTE
 *
 * For example, 3F -> 0b111111 means three substitutions
 */
static constexpr std::array<std::array<uint8_t, 7>, 9> levenshtein_mbleven2018_matrix = {{
    /* max edit distance 1 */
    {0x03}, /* len_diff 0 */
    {0x01}, /* len_diff 1 */
    /* max edit distance 2 */
    {0x0F, 0x09, 0x06}, /* len_diff 0 */
    {0x0D, 0x07},       /* len_diff 1 */
    {0x05},             /* len_diff 2 */
    /* max edit distance 3 */
    {0x3F, 0x27, 0x2D, 0x39, 0x36, 0x1E, 0x1B}, /* len_diff 0 */
    {0x3D, 0x37, 0x1F, 0x25, 0x19, 0x16},       /* len_diff 1 */
    {0x35, 0x1D, 0x17},                         /* len_diff 2 */
    {0x15},                                     /* len_diff 3 */
}};

template <typename InputIt1, typename InputIt2>
size_t levenshtein_mbleven2018(const Range<InputIt1>& s1, const Range<InputIt2>& s2, size_t max)
{
    size_t len1 = s1.size();
    size_t len2 = s2.size();
    assert(len1 > 0);
    assert(len2 > 0);
    assert(*s1.begin() != *s2.begin());
    assert(*std::prev(s1.end()) != *std::prev(s2.end()));

    if (len1 < len2) return levenshtein_mbleven2018(s2, s1, max);

    size_t len_diff = len1 - len2;

    if (max == 1) return max + static_cast<size_t>(len_diff == 1 || len1 != 1);

    size_t ops_index = (max + max * max) / 2 + len_diff - 1;
    auto& possible_ops = levenshtein_mbleven2018_matrix[ops_index];
    size_t dist = max + 1;

    for (uint8_t ops : possible_ops) {
        auto iter_s1 = s1.begin();
        auto iter_s2 = s2.begin();
        size_t cur_dist = 0;

        if (!ops) break;

        while (iter_s1 != s1.end() && iter_s2 != s2.end()) {
            if (*iter_s1 != *iter_s2) {
                cur_dist++;
                if (!ops) break;
                if (ops & 1) iter_s1++;
                if (ops & 2) iter_s2++;
#if defined(__GNUC__) && !defined(__clang__) && !defined(__ICC) && __GNUC__ < 10
#    pragma GCC diagnostic push
#    pragma GCC diagnostic ignored "-Wconversion"
#endif
                ops >>= 2;
#if defined(__GNUC__) && !defined(__clang__) && !defined(__ICC) && __GNUC__ < 10
#    pragma GCC diagnostic pop
#endif
            }
            else {
                iter_s1++;
                iter_s2++;
            }
        }
        cur_dist += static_cast<size_t>(std::distance(iter_s1, s1.end()) + std::distance(iter_s2, s2.end()));
        dist = std::min(dist, cur_dist);
    }

    return (dist <= max) ? dist : max + 1;
}

/**
 * @brief Bitparallel implementation of the Levenshtein distance.
 *
 * This implementation requires the first string to have a length <= 64.
 * The algorithm used is described @cite hyrro_2002 and has a time complexity
 * of O(N). Comments and variable names in the implementation follow the
 * paper. This implementation is used internally when the strings are short enough
 *
 * @tparam CharT1 This is the char type of the first sentence
 * @tparam CharT2 This is the char type of the second sentence
 *
 * @param s1
 *   string to compare with s2 (for type info check Template parameters above)
 * @param s2
 *   string to compare with s1 (for type info check Template parameters above)
 *
 * @return returns the levenshtein distance between s1 and s2
 */
template <bool RecordMatrix, bool RecordBitRow, typename PM_Vec, typename InputIt2>
auto levenshtein_hyrroe2003(const PM_Vec& PM, size_t len1, const Range<InputIt2>& s2,
                            size_t max = std::numeric_limits<size_t>::max())
    -> LevenshteinResult<RecordMatrix, RecordBitRow>
{
    assert(len1 != 0);

    /* VP is set to 1^m. Shifting by bitwidth would be undefined behavior */
    uint64_t VP = ~UINT64_C(0);
    uint64_t VN = 0;

    LevenshteinResult<RecordMatrix, RecordBitRow> res;
    res.dist = len1;
    RAPIDFUZZ_IF_CONSTEXPR (RecordMatrix) {
        auto& res_ = getMatrixRef(res);
        res_.VP = ShiftedBitMatrix<uint64_t>(s2.size(), 1, ~UINT64_C(0));
        res_.VN = ShiftedBitMatrix<uint64_t>(s2.size(), 1, 0);
    }

    /* mask used when computing D[m,j] in the paper 10^(m-1) */
    uint64_t mask = UINT64_C(1) << (len1 - 1);

    /* Searching */
    auto iter_s2 = s2.begin();
    for (size_t i = 0; iter_s2 != s2.end(); ++iter_s2, ++i) {
        /* Step 1: Computing D0 */
        uint64_t PM_j = PM.get(0, *iter_s2);
        uint64_t X = PM_j;
        uint64_t D0 = (((X & VP) + VP) ^ VP) | X | VN;

        /* Step 2: Computing HP and HN */
        uint64_t HP = VN | ~(D0 | VP);
        uint64_t HN = D0 & VP;

        /* Step 3: Computing the value D[m,j] */
        res.dist += bool(HP & mask);
        res.dist -= bool(HN & mask);

        /* Step 4: Computing Vp and VN */
        HP = (HP << 1) | 1;
        HN = (HN << 1);

        VP = HN | ~(D0 | HP);
        VN = HP & D0;

        RAPIDFUZZ_IF_CONSTEXPR (RecordMatrix) {
            auto& res_ = getMatrixRef(res);
            res_.VP[i][0] = VP;
            res_.VN[i][0] = VN;
        }
    }

    if (res.dist > max) res.dist = max + 1;

    RAPIDFUZZ_IF_CONSTEXPR (RecordBitRow) {
        auto& res_ = getBitRowRef(res);
        res_.first_block = 0;
        res_.last_block = 0;
        res_.prev_score = s2.size();
        res_.vecs.emplace_back(VP, VN);
    }

    return res;
}

#ifdef RAPIDFUZZ_SIMD
template <typename VecType, typename InputIt, int _lto_hack = RAPIDFUZZ_LTO_HACK>
void levenshtein_hyrroe2003_simd(MutableRange<size_t> scores, const detail::BlockPatternMatchVector& block,
                                 const VecType* s1_lengths, const VecType* s1_masks, const Range<InputIt>& s2,
                                 size_t score_cutoff) noexcept
{
#    ifdef RAPIDFUZZ_AVX2
    using namespace simd_avx2;
#    elif defined(RAPIDFUZZ_NEON)
    using namespace simd_neon;
#    else
    using namespace simd_sse2;
#    endif
    static constexpr size_t alignment = native_simd<VecType>::alignment;
    static constexpr size_t vec_width = native_simd<VecType>::size;
    static constexpr size_t vecs = native_simd<uint64_t>::size;
    assert(block.size() % vecs == 0);

    native_simd<VecType> zero(VecType(0));
    native_simd<VecType> one(1);
    size_t result_index = 0;

    for (size_t cur_vec = 0; cur_vec < block.size(); cur_vec += vecs) {
        /* VP is set to 1^m */
        native_simd<VecType> VP(static_cast<VecType>(-1));
        native_simd<VecType> VN(VecType(0));

        native_simd<VecType> currDist(s1_lengths + result_index);
        /* mask used when computing D[m,j] in the paper 10^(m-1) */
        native_simd<VecType> mask(s1_masks + result_index);

        for (const auto& ch : s2) {
            /* Step 1: Computing D0 */
            native_simd<VecType> X(block.get_row(cur_vec, ch));
            auto D0 = (((X & VP) + VP) ^ VP) | X | VN;

            /* Step 2: Computing HP and HN */
            auto HP = VN | ~(D0 | VP);
            auto HN = D0 & VP;

            /* Step 3: Computing the value D[m,j] */
            currDist += andnot(one, (HP & mask) == zero);
            currDist -= andnot(one, (HN & mask) == zero);

            /* Step 4: Computing Vp and VN */
            HP = (HP << 1) | one;
            HN = (HN << 1);

            VP = HN | ~(D0 | HP);
            VN = HP & D0;
        }

        alignas(alignment) std::array<VecType, vec_width> distances;
        currDist.store(distances.data());

        /* the counters store the distance modulo 2^bits. It lies in [min_dist, min_dist + len1] and len1
         * always fits into VecType, so it can be restored from min_dist. Empty strings are not handled by the
         * counters */
        for (size_t i = 0; i < vec_width; ++i) {
            size_t len1 = static_cast<size_t>(s1_lengths[result_index]);
            size_t min_dist = abs_diff(len1, s2.size());
            size_t score = len1 ? min_dist + static_cast<size_t>(static_cast<VecType>(
                                                 distances[i] - static_cast<VecType>(min_dist)))
                                : s2.size();
            scores[result_index] = (score <= score_cutoff) ? score : score_cutoff + 1;
            result_index++;
        }
    }
}

/**
 * @brief Hyyroe 2003 small band algorithm (see levenshtein_hyrroe2003_small_band) for a group of
 * native_simd<uint64_t>::size strings. The band (2 * max + 1 <= 63 diagonals) fits into a single word per
 * string and the window of the band moves along s2 identically for all lanes. Only the tracking of the
 * score in the last row depends on the length of the string of a lane.
 *
 * Requires max <= 31 and len1 > max for all active lanes.
 */
template <typename InputIt2>
void levenshtein_simd_small_band(size_t* dists, const BlockPatternMatchVector& PM, size_t word_offset,
                                 size_t words, const size_t* lens1, const bool* active,
                                 const Range<InputIt2>& s2, size_t max)
{
#    ifdef RAPIDFUZZ_AVX2
    using namespace simd_avx2;
#    elif defined(RAPIDFUZZ_NEON)
    using namespace simd_neon;
#    else
    using namespace simd_sse2;
#    endif
    static constexpr size_t lanes = native_simd<uint64_t>::size;
    static constexpr bool extended_ascii_only =
        BlockPatternMatchVector::extended_ascii_only<iter_value_t<InputIt2>>();

    const size_t n = s2.size();

    /* the lanes use the diagonal to track the score until column len1 - max and the last row afterwards */
    std::array<uint64_t, lanes> switch_col_, break_score_, failed_;
    size_t min_switch_col = n;
    for (size_t j = 0; j < lanes; ++j) {
        if (active[j]) {
            switch_col_[j] = lens1[j] - max;
            break_score_[j] = 2 * max + n - lens1[j];
            failed_[j] = 0;
            min_switch_col = std::min<size_t>(min_switch_col, lens1[j] - max);
        }
        else {
            switch_col_[j] = 0;
            break_score_[j] = 0;
            failed_[j] = ~UINT64_C(0);
        }
    }

    const native_simd<uint64_t> switch_col(switch_col_.data());
    const native_simd<uint64_t> break_score(break_score_.data());
    native_simd<uint64_t> failed(failed_.data());
    native_simd<uint64_t> horizontal_mask(static_cast<uint64_t>(0));
    const native_simd<uint64_t> zero(static_cast<uint64_t>(0));
    const native_simd<uint64_t> horizontal_start(UINT64_C(1) << 62);
    const native_simd<uint64_t> max_v(static_cast<uint64_t>(max));

    native_simd<uint64_t> VP(~UINT64_C(0) << (64 - max - 1));
    native_simd<uint64_t> VN(zero);

    struct Column {
        native_simd<uint64_t> D0, HP, HN;
    };

    auto column = [&](size_t i) -> Column {
        const auto ch = s2[i];
        ptrdiff_t start_pos = static_cast<ptrdiff_t>(max) + 1 - 64 + static_cast<ptrdiff_t>(i);

        /* Step 1: Computing D0 */
        native_simd<uint64_t> X(zero);
        if (start_pos < 0) {
            const uint64_t* PM_block = PM.get_row(word_offset, ch);
            X = native_simd<uint64_t>(PM_block) << static_cast<int>(-start_pos);
        }
        else {
            size_t word = static_cast<size_t>(start_pos) / 64;
            int word_pos = static_cast<int>(static_cast<size_t>(start_pos) % 64);

            if (word < words) {
                const uint64_t* PM_row = nullptr;
                RAPIDFUZZ_IF_CONSTEXPR (extended_ascii_only) PM_row = PM.get_row(word_offset, ch);

                const uint64_t* PM_block =
                    extended_ascii_only ? PM_row + word * lanes : PM.get_row(word_offset + word * lanes, ch);
                X = native_simd<uint64_t>(PM_block) >> word_pos;

                if (word + 1 < words && word_pos != 0) {
                    const uint64_t* PM_block2 = extended_ascii_only
                                                    ? PM_row + (word + 1) * lanes
                                                    : PM.get_row(word_offset + (word + 1) * lanes, ch);
                    X |= native_simd<uint64_t>(PM_block2) << (64 - word_pos);
                }
            }
        }
        native_simd<uint64_t> D0 = (((X & VP) + VP) ^ VP) | X | VN;

        /* Step 2: Computing HP and HN */
        native_simd<uint64_t> HP = VN | ~(D0 | VP);
        native_simd<uint64_t> HN = D0 & VP;

        /* Step 4: Computing Vp and VN */
        VP = HN | ~((D0 >> 1) | HP);
        VN = (D0 >> 1) & HP;
        return {D0, HP, HN};
    };

    auto all_failed = [&]() {
        std::array<uint64_t, lanes> failed_arr;
        failed.storeu(failed_arr.data());
        bool all = true;
        for (size_t j = 0; j < lanes; ++j)
            all &= failed_arr[j] != 0;
        return all;
    };

    /* Phase 1: all lanes track the diagonal. The score of a lane is max + i - (number of columns, where
     * the top bit of D0 is set). It never decreases in this phase, so it is enough to check it every few
     * columns. */
    size_t i = 0;
    const size_t phase1_end = std::min(min_switch_col, n);
    native_simd<uint64_t> diag_sum(zero);
    while (i < phase1_end) {
        size_t block_end = std::min(phase1_end, i + 8);
        for (; i < block_end; ++i)
            diag_sum += column(i).D0 >> 63;

        native_simd<uint64_t> curr = max_v + native_simd<uint64_t>(static_cast<uint64_t>(i)) - diag_sum;
        failed |= curr > break_score;
        if (all_failed()) break;
    }
    native_simd<uint64_t> curr_dist = max_v + native_simd<uint64_t>(static_cast<uint64_t>(i)) - diag_sum;
    failed |= curr_dist > break_score;

    /* Phase 2: the lanes switch from the diagonal to the last row at different columns */
    if (!all_failed()) {
        for (; i < n; ++i) {
            auto c = column(i);

            const native_simd<uint64_t> col(static_cast<uint64_t>(i));
            horizontal_mask |= (switch_col == col) & horizontal_start;
            native_simd<uint64_t> on_diagonal = switch_col > col;

            curr_dist += ((~c.D0) >> 63) & on_diagonal;
            curr_dist -= ~((c.HP & horizontal_mask) == zero);
            curr_dist += ~((c.HN & horizontal_mask) == zero);
            horizontal_mask = horizontal_mask >> 1;

            failed |= curr_dist > break_score;
            if ((i & 7) == 7 && all_failed()) break;
        }
    }

    std::array<uint64_t, lanes> failed_res, dist_;
    failed.storeu(failed_res.data());
    curr_dist.storeu(dist_.data());
    for (size_t j = 0; j < lanes; ++j) {
        if (!active[j]) continue;
        dists[j] = (!failed_res[j] && dist_[j] <= max) ? static_cast<size_t>(dist_[j]) : max + 1;
    }
}

/**
 * @brief lanes of a batch, which can be within max edits of s2, and for these lanes e = len - n + max (in
 * [0, 2 * max]), where n is the length of s2. Only lanes with more than max_cutoff characters are active.
 */
template <typename T>
struct SmallBandCandidates {
    typename SmallBandSimd<T>::type active;
    typename SmallBandSimd<T>::type e;
};

template <typename T>
static inline SmallBandCandidates<T> small_band_candidates(const SmallBandBatch<T>& sb, size_t n, size_t max)
{
    using V = typename SmallBandSimd<T>::type;
    using Storage = MultiSmallBandStorage<T>;
    static constexpr size_t lanes = V::size;

    auto make = [](size_t x) { return V(static_cast<T>(x)); };
    const V maxv = make(max);
    const V zero = make(0);

    /* len - n modulo 2^W is exact, unless a length is at least 2^W - max away from n */
    const size_t far = (static_cast<size_t>(1) << Storage::W) - max;
    if (n - std::min(n, sb.min_len) < far && std::max(n, sb.max_len) - n < far) {
        const V d = V(sb.lens) - make(n);
        const V pos_ok = ~(d > maxv);
        const V neg_ok = ~(d == zero) & ~((zero - d) > maxv);
        const V active = V(sb.regular) & (pos_ok | neg_ok);
        return {active, (d + maxv) & active};
    }

    alignas(32) T active_[lanes];
    alignas(32) T e_[lanes];
    for (size_t j = 0; j < lanes; ++j) {
        const size_t len = sb.str_lens[j];
        const bool close = len > Storage::max_cutoff && len + max >= n && len <= n + max;
        active_[j] = close ? static_cast<T>(~static_cast<T>(0)) : static_cast<T>(0);
        e_[j] = close ? static_cast<T>(len + max - n) : static_cast<T>(0);
    }
    return {V(active_), V(e_)};
}

/**
 * @brief small band algorithm for max <= (W - 2) / 2 with one string per lane (W is the number of bits of T).
 * Handles strings with more than (W - 2) / 2 characters. The result of all other lanes is max + 1.
 */
template <typename T, typename InputIt2>
void levenshtein_simd_narrow_band(size_t* dists, const SmallBandBatch<T>& sb, const Range<InputIt2>& s2,
                                  size_t max)
{
    using V = typename SmallBandSimd<T>::type;
    using Storage = MultiSmallBandStorage<T>;
    static constexpr size_t lanes = V::size;
    static constexpr int W = Storage::W;
    static constexpr size_t words_per_vec = Storage::words_per_vec;

    const size_t n = s2.size();

    if (!sb.has_regular || n + max < sb.min_len || n > sb.max_len + max) {
        std::fill(dists, dists + lanes, max + 1);
        return;
    }

    auto make = [](size_t x) { return V(static_cast<T>(x)); };

    const SmallBandCandidates<T> candidates = small_band_candidates(sb, n, max);
    const V active = candidates.active;
    const V e = candidates.e;

    /* all active lanes switch to the last row in the last 2 * max columns */
    const size_t base = n > 2 * max ? n - 2 * max : 0;
    const V switch_rel = (e + make(n - 2 * max - base)) & active;
    const V break_score = (make(3 * max) - e) & active;
    V failed = ~active;

    const V maxv = make(max);
    const V zero = make(0);
    const V horizontal_start = make(static_cast<size_t>(1) << (W - 2));
    V horizontal_mask(zero);
    V VP = make(~static_cast<size_t>(0) << (W - max - 1));
    V VN(zero);
    V curr = make(max);

    struct Column {
        V D0, HP, HN;
    };

    auto column = [&](size_t i) -> Column {
        const size_t sp = max + i + 1;
        const size_t jb = sp / W;
        const int r = static_cast<int>(sp % W);
        const size_t word = sb.word_base + jb * words_per_vec;
        const V lo(sb.PM->get_row(word, s2[i]));
        const V hi(sb.PM->get_row(word + words_per_vec, s2[i]));
        const V X = (lo >> r) | (hi << (W - r));

        V D0 = (((X & VP) + VP) ^ VP) | X | VN;
        V HP = VN | ~(D0 | VP);
        V HN = D0 & VP;
        V D0s = D0 >> 1;
        VP = HN | ~(D0s | HP);
        VN = D0s & HP;
        return {D0, HP, HN};
    };

    auto all_failed = [&]() {
        alignas(32) uint64_t arr[words_per_vec];
        failed.storeu(reinterpret_cast<T*>(arr));
        uint64_t all = ~UINT64_C(0);
        for (size_t j = 0; j < words_per_vec; ++j)
            all &= arr[j];
        return all == ~UINT64_C(0);
    };

    if (all_failed()) {
        std::fill(dists, dists + lanes, max + 1);
        return;
    }

    size_t i = 0;
    const size_t phase1_end = std::min(base, n);
    while (i < phase1_end) {
        const size_t block_end = std::min(phase1_end, i + 4);
        for (; i < block_end; ++i)
            curr += (~column(i).D0) >> (W - 1);

        failed |= curr > break_score;
        if (all_failed()) break;
    }
    failed |= curr > break_score;

    if (!all_failed()) {
        for (; i < n; ++i) {
            const auto c = column(i);

            const V rel = make(i - base);
            horizontal_mask |= (switch_rel == rel) & horizontal_start;
            const V on_diagonal = switch_rel > rel;

            curr += (((~c.D0) >> (W - 1)) & on_diagonal);
            curr -= ~((c.HP & horizontal_mask) == zero);
            curr += ~((c.HN & horizontal_mask) == zero);
            horizontal_mask = horizontal_mask >> 1;

            failed |= curr > break_score;
            if ((i & 3) == 3 && all_failed()) break;
        }
    }

    const V ok = ~failed & ~(curr > maxv);
    const V res = (curr & ok) | (make(max + 1) & ~ok);
    alignas(32) T res_[lanes];
    res.storeu(res_);
    for (size_t j = 0; j < lanes; ++j)
        dists[j] = res_[j];
}

/**
 * @brief Hyyroe 2003 algorithm for the strings with at most (W - 2) / 2 characters, which fit into a lane.
 * Overwrites the results of these lanes in dists.
 *
 * Requires sb.has_short.
 */
template <typename T, typename InputIt2>
void levenshtein_simd_narrow_short(size_t* dists, const SmallBandBatch<T>& sb, const Range<InputIt2>& s2,
                                   size_t max)
{
    using V = typename SmallBandSimd<T>::type;
    using Storage = MultiSmallBandStorage<T>;
    static constexpr size_t lanes = V::size;
    static constexpr size_t words_per_vec = Storage::words_per_vec;

    const size_t n = s2.size();

    /* longer s2 is more than max edits away from all of these strings, which also prevents overflows */
    if (n > Storage::max_cutoff + max) return;

    const V zero(static_cast<T>(0));
    const V one(static_cast<T>(1));
    V VP(static_cast<T>(~static_cast<T>(0)));
    V VN(zero);
    V curr(sb.short_lens);
    const V mask(sb.short_masks);

    const size_t word = sb.word_base + words_per_vec;
    for (const auto& ch : s2) {
        const V X(sb.PM->get_row(word, ch));
        const V D0 = (((X & VP) + VP) ^ VP) | X | VN;

        V HP = VN | ~(D0 | VP);
        V HN = D0 & VP;

        curr -= ~((HP & mask) == zero);
        curr += ~((HN & mask) == zero);

        HP = (HP << 1) | one;
        HN = HN << 1;

        VP = HN | ~(D0 | HP);
        VN = HP & D0;
    }

    alignas(32) T res_[lanes];
    curr.storeu(res_);
    for (size_t j = 0; j < lanes; ++j) {
        const size_t len1 = sb.str_lens[j];
        if (len1 > Storage::max_cutoff) continue;

        const size_t score = len1 ? static_cast<size_t>(res_[j]) : n;
        dists[j] = score <= max ? score : max + 1;
    }
}

/**
 * @brief blockwise uniform Levenshtein distance of a group of native_simd<uint64_t>::size strings (one per
 * lane) against s2. See MultiLongPatternStorage for the layout of the bitvectors.
 *
 * Instead of tracking the score of the last bit of every string, the distance is calculated from the
 * vertical deltas in the final column: D[m][n] = D[0][n] + sum(VP) - sum(VN).
 *
 * The Ukkonen band only depends on the diagonals, which are the same for all lanes, so all lanes process
 * the same blocks in every column. Strings which differ by more than max in length are ignored.
 *
 * @param dists   result array with `lanes` elements. Receives the distance for every lane, or max + 1 when
 *                it exceeds max
 */
template <typename InputIt2>
void levenshtein_simd_blockwise(size_t* dists, const BlockPatternMatchVector& PM, size_t word_offset,
                                size_t words, const size_t* lens1, const Range<InputIt2>& s2, size_t max)
{
#    ifdef RAPIDFUZZ_AVX2
    using namespace simd_avx2;
#    elif defined(RAPIDFUZZ_NEON)
    using namespace simd_neon;
#    else
    using namespace simd_sse2;
#    endif
    static constexpr size_t lanes = native_simd<uint64_t>::size;
    static constexpr ptrdiff_t word_size = 64;
    static constexpr bool extended_ascii_only =
        BlockPatternMatchVector::extended_ascii_only<iter_value_t<InputIt2>>();

    const size_t len2 = s2.size();
    const ptrdiff_t n = static_cast<ptrdiff_t>(len2);

    /* the band is the union of the diagonals [lo, hi] (column - row), that can be part of a path with at
     * most max edits, of all lanes */
    ptrdiff_t band_lo = 0;
    ptrdiff_t band_hi = 0;
    bool any_active = false;
    bool active[lanes];

    for (size_t j = 0; j < lanes; ++j) {
        size_t m = lens1[j];
        active[j] = false;
        if (m == 0) {
            dists[j] = (len2 <= max) ? len2 : max + 1;
            continue;
        }

        dists[j] = max + 1;
        size_t k = std::min(max, std::max(m, len2));
        if (abs_diff(m, len2) > k) continue;

        active[j] = true;
        ptrdiff_t delta = n - static_cast<ptrdiff_t>(m);
        ptrdiff_t half = static_cast<ptrdiff_t>((k - abs_diff(m, len2)) / 2);
        ptrdiff_t lo = std::min<ptrdiff_t>(0, delta) - half;
        ptrdiff_t hi = std::max<ptrdiff_t>(0, delta) + half;
        band_lo = any_active ? std::min(band_lo, lo) : lo;
        band_hi = any_active ? std::max(band_hi, hi) : hi;
        any_active = true;
    }

    if (!any_active) return;

    /* small band optimization: the band fits into a single word */
    if (max <= 31) {
        bool small_band = true;
        for (size_t j = 0; j < lanes; ++j)
            if (active[j] && lens1[j] <= max) small_band = false;

        if (small_band) {
            levenshtein_simd_small_band(dists, PM, word_offset, words, lens1, active, s2, max);
            return;
        }
    }

    std::vector<uint64_t> VP(words * lanes, ~UINT64_C(0));
    std::vector<uint64_t> VN(words * lanes, 0);

    /* T is the score D[64 * first_block][column] of the row above the first block of the band */
    std::array<uint64_t, lanes> T;
    T.fill(0);
    size_t first_block = 0;

    const native_simd<uint64_t> one(static_cast<uint64_t>(1));

    /* the diagonal score is at most col, so it can not exceed max before column max + 1 */
    ptrdiff_t next_check = static_cast<ptrdiff_t>(std::min<size_t>(max, len2)) + 1;
    auto iter_s2 = s2.begin();
    for (ptrdiff_t col = 1; col <= n; ++col, ++iter_s2) {
        /* band in bit indices (row - 1) */
        ptrdiff_t first_bit = col - band_hi - 1;
        ptrdiff_t last_bit = col - band_lo - 1;
        size_t new_first = first_bit > 0 ? static_cast<size_t>(first_bit / word_size) : 0;
        size_t last_block = std::min(words - 1, static_cast<size_t>(last_bit / word_size));

        /* the band left the matrix, so the distance is larger than max for all lanes */
        if (new_first >= words) return;

        /* the blocks above the band do not change anymore. Move their score into T */
        for (; first_block < new_first; ++first_block) {
            auto vp = popcount(native_simd<uint64_t>(&VP[first_block * lanes]));
            auto vn = popcount(native_simd<uint64_t>(&VN[first_block * lanes]));
            for (size_t j = 0; j < lanes; ++j)
                T[j] += static_cast<uint64_t>(vp[j]) - static_cast<uint64_t>(vn[j]);
        }
        for (size_t j = 0; j < lanes; ++j)
            T[j] += 1;

        native_simd<uint64_t> HP_carry = one;
        native_simd<uint64_t> HN_carry(static_cast<uint64_t>(0));
        const uint64_t* PM_row = nullptr;
        RAPIDFUZZ_IF_CONSTEXPR (extended_ascii_only) PM_row = PM.get_row(word_offset, *iter_s2);

        for (size_t block = first_block; block <= last_block; ++block) {
            const uint64_t* PM_block = extended_ascii_only
                                           ? PM_row + block * lanes
                                           : PM.get_row(word_offset + block * lanes, *iter_s2);

            native_simd<uint64_t> VP_b(&VP[block * lanes]);
            native_simd<uint64_t> VN_b(&VN[block * lanes]);

            /* Step 1: Computing D0 */
            native_simd<uint64_t> X = native_simd<uint64_t>(PM_block) | HN_carry;
            native_simd<uint64_t> D0 = (((X & VP_b) + VP_b) ^ VP_b) | X | VN_b;

            /* Step 2: Computing HP and HN */
            native_simd<uint64_t> HP = VN_b | ~(D0 | VP_b);
            native_simd<uint64_t> HN = D0 & VP_b;

            native_simd<uint64_t> HP_carry_next = HP >> 63;
            native_simd<uint64_t> HN_carry_next = HN >> 63;

            /* Step 4: Computing VP and VN */
            HP = (HP << 1) | HP_carry;
            HN = (HN << 1) | HN_carry;
            HP_carry = HP_carry_next;
            HN_carry = HN_carry_next;

            (HN | ~(D0 | HP)).storeu(&VP[block * lanes]);
            (HP & D0).storeu(&VN[block * lanes]);
        }

        /* D[row][col] can never be smaller than the value earlier on the same diagonal. So the score on the
         * diagonal of the last cell is a lower bound of the distance. Stop once it exceeds max for all
         * lanes. The score on a diagonal grows by at most 1 per column, so after a check which finds a
         * lane with score d, none of the lanes can be sure to exceed max before max + 1 - d more columns. */
        if (col >= next_check) {
            bool any_alive = false;
            ptrdiff_t skip = 32;
            for (size_t j = 0; j < lanes; ++j) {
                if (!active[j]) continue;

                ptrdiff_t row = col - (n - static_cast<ptrdiff_t>(lens1[j]));
                if (row < 1) {
                    any_alive = true;
                    break;
                }

                uint64_t dist = T[j];
                size_t remaining = static_cast<size_t>(row) - first_block * 64;
                for (size_t block = first_block; remaining > 0; ++block) {
                    size_t bits = std::min<size_t>(64, remaining);
                    uint64_t mask = (bits == 64) ? ~UINT64_C(0) : ((UINT64_C(1) << bits) - 1);
                    dist += popcount(VP[block * lanes + j] & mask);
                    dist -= popcount(VN[block * lanes + j] & mask);
                    remaining -= bits;
                }
                if (dist <= max) {
                    any_alive = true;
                    skip = std::max<ptrdiff_t>(
                        skip, static_cast<ptrdiff_t>(std::min<uint64_t>(max - dist, len2)) + 1);
                    break;
                }
            }
            if (!any_alive) return;
            next_check = col + skip;
        }
    }

    for (size_t j = 0; j < lanes; ++j) {
        size_t m = lens1[j];
        if (!active[j]) continue;

        uint64_t dist = T[j];
        for (size_t block = first_block; block < words; ++block) {
            size_t bits = (m > block * 64) ? std::min<size_t>(64, m - block * 64) : 0;
            if (bits == 0) break;
            uint64_t mask = (bits == 64) ? ~UINT64_C(0) : ((UINT64_C(1) << bits) - 1);
            dist += popcount(VP[block * lanes + j] & mask);
            dist -= popcount(VN[block * lanes + j] & mask);
        }
        dists[j] = (dist <= max) ? static_cast<size_t>(dist) : max + 1;
    }
}
#endif

template <typename InputIt2>
size_t levenshtein_hyrroe2003_small_band(const BlockPatternMatchVector& PM, size_t len1,
                                         const Range<InputIt2>& s2, size_t max)
{
    static constexpr bool extended_ascii_only =
        BlockPatternMatchVector::extended_ascii_only<iter_value_t<InputIt2>>();

    /* VP is set to 1^m. */
    uint64_t VP = ~UINT64_C(0) << (64 - max - 1);
    uint64_t VN = 0;

    const auto words = PM.size();
    size_t currDist = max;
    uint64_t diagonal_mask = UINT64_C(1) << 63;
    uint64_t horizontal_mask = UINT64_C(1) << 62;
    ptrdiff_t start_pos = static_cast<ptrdiff_t>(max) + 1 - 64;

    /* score can decrease along the horizontal, but not along the diagonal */
    size_t break_score = 2 * max + s2.size() - len1;

    /* Searching */
    size_t i = 0;
    if (len1 > max) {
        for (; i < len1 - max; ++i, ++start_pos) {
            /* Step 1: Computing D0 */
            uint64_t PM_j = 0;
            if (start_pos < 0) {
                PM_j = PM.get(0, s2[i]) << (-start_pos);
            }
            else {
                size_t word = static_cast<size_t>(start_pos) / 64;
                size_t word_pos = static_cast<size_t>(start_pos) % 64;

                const uint64_t* PM_row = PM.get_row(word, s2[i]);
                PM_j = PM_row[0] >> word_pos;

                if (word + 1 < words && word_pos != 0) {
                    bool same_row =
                        extended_ascii_only || (word + 1) % BlockPatternMatchVector::group_size != 0;
                    PM_j |= (same_row ? PM_row[1] : PM.get(word + 1, s2[i])) << (64 - word_pos);
                }
            }
            uint64_t X = PM_j;
            uint64_t D0 = (((X & VP) + VP) ^ VP) | X | VN;

            /* Step 2: Computing HP and HN */
            uint64_t HP = VN | ~(D0 | VP);
            uint64_t HN = D0 & VP;

            /* Step 3: Computing the value D[m,j] */
            currDist += !bool(D0 & diagonal_mask);

            if (currDist > break_score) return max + 1;

            /* Step 4: Computing Vp and VN */
            VP = HN | ~((D0 >> 1) | HP);
            VN = (D0 >> 1) & HP;
        }
    }

    for (; i < s2.size(); ++i, ++start_pos) {
        /* Step 1: Computing D0 */
        uint64_t PM_j = 0;
        if (start_pos < 0) {
            PM_j = PM.get(0, s2[i]) << (-start_pos);
        }
        else {
            size_t word = static_cast<size_t>(start_pos) / 64;
            size_t word_pos = static_cast<size_t>(start_pos) % 64;

            const uint64_t* PM_row = PM.get_row(word, s2[i]);
            PM_j = PM_row[0] >> word_pos;

            if (word + 1 < words && word_pos != 0) {
                bool same_row = extended_ascii_only || (word + 1) % BlockPatternMatchVector::group_size != 0;
                PM_j |= (same_row ? PM_row[1] : PM.get(word + 1, s2[i])) << (64 - word_pos);
            }
        }
        uint64_t X = PM_j;
        uint64_t D0 = (((X & VP) + VP) ^ VP) | X | VN;

        /* Step 2: Computing HP and HN */
        uint64_t HP = VN | ~(D0 | VP);
        uint64_t HN = D0 & VP;

        /* Step 3: Computing the value D[m,j] */
        currDist += bool(HP & horizontal_mask);
        currDist -= bool(HN & horizontal_mask);
        horizontal_mask >>= 1;

        if (currDist > break_score) return max + 1;

        /* Step 4: Computing Vp and VN */
        VP = HN | ~((D0 >> 1) | HP);
        VN = (D0 >> 1) & HP;
    }

    return (currDist <= max) ? currDist : max + 1;
}

template <bool RecordMatrix, typename InputIt1, typename InputIt2>
auto levenshtein_hyrroe2003_small_band(const Range<InputIt1>& s1, const Range<InputIt2>& s2, size_t max)
    -> LevenshteinResult<RecordMatrix, false>
{
    assert(max <= s1.size());
    assert(max <= s2.size());
    assert(s2.size() >= s1.size() - max);

    /* VP is set to 1^m. Shifting by bitwidth would be undefined behavior */
    uint64_t VP = ~UINT64_C(0) << (64 - max - 1);
    uint64_t VN = 0;

    LevenshteinResult<RecordMatrix, false> res;
    res.dist = max;
    RAPIDFUZZ_IF_CONSTEXPR (RecordMatrix) {
        auto& res_ = getMatrixRef(res);
        res_.VP = ShiftedBitMatrix<uint64_t>(s2.size(), 1, ~UINT64_C(0));
        res_.VN = ShiftedBitMatrix<uint64_t>(s2.size(), 1, 0);

        ptrdiff_t start_offset = static_cast<ptrdiff_t>(max) + 2 - 64;
        for (size_t i = 0; i < s2.size(); ++i) {
            res_.VP.set_offset(i, start_offset + static_cast<ptrdiff_t>(i));
            res_.VN.set_offset(i, start_offset + static_cast<ptrdiff_t>(i));
        }
    }

    uint64_t diagonal_mask = UINT64_C(1) << 63;
    uint64_t horizontal_mask = UINT64_C(1) << 62;

    /* score can decrease along the horizontal, but not along the diagonal */
    size_t break_score = 2 * max + s2.size() - (s1.size());
    HybridGrowingHashmap<typename Range<InputIt1>::value_type, std::pair<ptrdiff_t, uint64_t>> PM;

    auto iter_s1 = s1.begin();
    for (ptrdiff_t j = -static_cast<ptrdiff_t>(max); j < 0; ++iter_s1, ++j) {
        auto& x = PM[*iter_s1];
        /* a character seen for the first time has x = {0, 0}: there are no bits to shift,
         * and j - x.first would be a negative shift */
        if (x.second) x.second = shr64(x.second, j - x.first);
        x.second |= UINT64_C(1) << 63;
        x.first = j;
    }

    /* Searching */
    size_t i = 0;
    auto iter_s2 = s2.begin();
    for (; i < s1.size() - max; ++iter_s2, ++iter_s1, ++i) {
        /* Step 1: Computing D0 */
        /* update bitmasks online */
        uint64_t PM_j = 0;
        {
            auto& x = PM[*iter_s1];
            x.second = shr64(x.second, static_cast<ptrdiff_t>(i) - x.first) | (UINT64_C(1) << 63);
            x.first = static_cast<ptrdiff_t>(i);
        }
        {
            auto x = PM.get(*iter_s2);
            PM_j = shr64(x.second, static_cast<ptrdiff_t>(i) - x.first);
        }

        uint64_t X = PM_j;
        uint64_t D0 = (((X & VP) + VP) ^ VP) | X | VN;

        /* Step 2: Computing HP and HN */
        uint64_t HP = VN | ~(D0 | VP);
        uint64_t HN = D0 & VP;

        /* Step 3: Computing the value D[m,j] */
        res.dist += !bool(D0 & diagonal_mask);

        if (res.dist > break_score) {
            res.dist = max + 1;
            return res;
        }

        /* Step 4: Computing Vp and VN */
        VP = HN | ~((D0 >> 1) | HP);
        VN = (D0 >> 1) & HP;

        RAPIDFUZZ_IF_CONSTEXPR (RecordMatrix) {
            auto& res_ = getMatrixRef(res);
            res_.VP[i][0] = VP;
            res_.VN[i][0] = VN;
        }
    }

    for (; i < s2.size(); ++iter_s2, ++i) {
        /* Step 1: Computing D0 */
        /* update bitmasks online */
        uint64_t PM_j = 0;
        if (iter_s1 != s1.end()) {
            auto& x = PM[*iter_s1];
            x.second = shr64(x.second, static_cast<ptrdiff_t>(i) - x.first) | (UINT64_C(1) << 63);
            x.first = static_cast<ptrdiff_t>(i);
            ++iter_s1;
        }
        {
            auto x = PM.get(*iter_s2);
            PM_j = shr64(x.second, static_cast<ptrdiff_t>(i) - x.first);
        }

        uint64_t X = PM_j;
        uint64_t D0 = (((X & VP) + VP) ^ VP) | X | VN;

        /* Step 2: Computing HP and HN */
        uint64_t HP = VN | ~(D0 | VP);
        uint64_t HN = D0 & VP;

        /* Step 3: Computing the value D[m,j] */
        res.dist += bool(HP & horizontal_mask);
        res.dist -= bool(HN & horizontal_mask);
        horizontal_mask >>= 1;

        if (res.dist > break_score) {
            res.dist = max + 1;
            return res;
        }

        /* Step 4: Computing Vp and VN */
        VP = HN | ~((D0 >> 1) | HP);
        VN = (D0 >> 1) & HP;

        RAPIDFUZZ_IF_CONSTEXPR (RecordMatrix) {
            auto& res_ = getMatrixRef(res);
            res_.VP[i][0] = VP;
            res_.VN[i][0] = VN;
        }
    }

    if (res.dist > max) res.dist = max + 1;

    return res;
}

/**
 * @param stop_row specifies the row to record when using RecordBitRow
 */
template <bool RecordMatrix, bool RecordBitRow, typename InputIt2>
auto levenshtein_hyrroe2003_block(const BlockPatternMatchVector& PM, size_t len1, const Range<InputIt2>& s2,
                                  size_t max = std::numeric_limits<size_t>::max(),
                                  size_t stop_row = std::numeric_limits<size_t>::max())
    -> LevenshteinResult<RecordMatrix, RecordBitRow>
{
    static constexpr bool extended_ascii_only =
        BlockPatternMatchVector::extended_ascii_only<iter_value_t<InputIt2>>();

    LevenshteinResult<RecordMatrix, RecordBitRow> res;
    if (max < abs_diff(len1, s2.size())) {
        res.dist = max + 1;
        return res;
    }

    size_t word_size = sizeof(uint64_t) * 8;
    size_t words = PM.size();
    std::vector<LevenshteinRow> vecs(words);
    std::vector<size_t> scores(words);
    uint64_t Last = UINT64_C(1) << ((len1 - 1) % word_size);

    for (size_t i = 0; i < words - 1; ++i)
        scores[i] = (i + 1) * word_size;

    scores[words - 1] = len1;

    RAPIDFUZZ_IF_CONSTEXPR (RecordMatrix) {
        auto& res_ = getMatrixRef(res);
        size_t full_band = std::min(len1, 2 * max + 1);
        size_t full_band_words = std::min(words, full_band / word_size + 2);
        res_.VP = ShiftedBitMatrix<uint64_t>(s2.size(), full_band_words, ~UINT64_C(0));
        res_.VN = ShiftedBitMatrix<uint64_t>(s2.size(), full_band_words, 0);
    }

    RAPIDFUZZ_IF_CONSTEXPR (RecordBitRow) {
        auto& res_ = getBitRowRef(res);
        res_.first_block = 0;
        res_.last_block = 0;
        res_.prev_score = 0;
    }

    max = std::min(max, std::max(len1, s2.size()));

    /* first_block is the index of the first block in Ukkonen band. */
    size_t first_block = 0;
    /* last_block is the index of the last block in Ukkonen band. */
    size_t last_block =
        std::min(words, ceil_div(std::min(max, (max + len1 - s2.size()) / 2) + 1, word_size)) - 1;

    /* Searching */
    auto iter_s2 = s2.begin();
    for (size_t row = 0; row < s2.size(); ++iter_s2, ++row) {
        uint64_t HP_carry = 1;
        uint64_t HN_carry = 0;

        RAPIDFUZZ_IF_CONSTEXPR (RecordMatrix) {
            auto& res_ = getMatrixRef(res);
            res_.VP.set_offset(row, static_cast<ptrdiff_t>(first_block * word_size));
            res_.VN.set_offset(row, static_cast<ptrdiff_t>(first_block * word_size));
        }

        auto advance_block = [&](size_t word, uint64_t PM_j) {
            /* Step 1: Computing D0 */
            uint64_t VN = vecs[word].VN;
            uint64_t VP = vecs[word].VP;

            uint64_t X = PM_j | HN_carry;
            uint64_t D0 = (((X & VP) + VP) ^ VP) | X | VN;

            /* Step 2: Computing HP and HN */
            uint64_t HP = VN | ~(D0 | VP);
            uint64_t HN = D0 & VP;

            uint64_t HP_carry_temp = HP_carry;
            uint64_t HN_carry_temp = HN_carry;
            if (word < words - 1) {
                HP_carry = HP >> 63;
                HN_carry = HN >> 63;
            }
            else {
                HP_carry = bool(HP & Last);
                HN_carry = bool(HN & Last);
            }

            /* Step 4: Computing Vp and VN */
            HP = (HP << 1) | HP_carry_temp;
            HN = (HN << 1) | HN_carry_temp;

            vecs[word].VP = HN | ~(D0 | HP);
            vecs[word].VN = HP & D0;

            RAPIDFUZZ_IF_CONSTEXPR (RecordMatrix) {
                auto& res_ = getMatrixRef(res);
                res_.VP[row][word - first_block] = vecs[word].VP;
                res_.VN[row][word - first_block] = vecs[word].VN;
            }

            return static_cast<int64_t>(HP_carry) - static_cast<int64_t>(HN_carry);
        };

        auto get_row_num = [&](size_t word) {
            if (word + 1 == words) return len1 - 1;
            return (word + 1) * word_size - 1;
        };

        /* 1 byte characters fetch the row once, others reload it at the start of each group */
        const uint64_t* PM_row = extended_ascii_only ? PM.get_row(0, *iter_s2) + first_block : nullptr;
        for (size_t word = first_block; word <= last_block /* - 1*/; word++) {
            if (!extended_ascii_only &&
                (word == first_block || word % BlockPatternMatchVector::group_size == 0))
                PM_row = PM.get_row(word, *iter_s2);
            /* Step 3: Computing the value D[m,j] */
            scores[word] =
                static_cast<size_t>(static_cast<ptrdiff_t>(scores[word]) + advance_block(word, *PM_row++));
        }

        max = static_cast<size_t>(
            std::min(static_cast<ptrdiff_t>(max),
                     static_cast<ptrdiff_t>(scores[last_block]) +
                         std::max(static_cast<ptrdiff_t>(s2.size()) - static_cast<ptrdiff_t>(row) - 1,
                                  static_cast<ptrdiff_t>(len1) -
                                      (static_cast<ptrdiff_t>((1 + last_block) * word_size - 1) - 1))));

        /*---------- Adjust number of blocks according to Ukkonen ----------*/
        // todo on the last word instead of word_size often len1 % 64 should be used

        /* Band adjustment: last_block */
        /*  If block is not beneath band, calculate next block. Only next because others are certainly beneath
         * band. */
        if (last_block + 1 < words) {
            ptrdiff_t cond = static_cast<ptrdiff_t>(max + 2 * word_size + row + len1) -
                             static_cast<ptrdiff_t>(scores[last_block] + 2 + s2.size());
            if (static_cast<ptrdiff_t>(get_row_num(last_block)) < cond) {
                last_block++;
                vecs[last_block].VP = ~UINT64_C(0);
                vecs[last_block].VN = 0;

                size_t chars_in_block = (last_block + 1 == words) ? ((len1 - 1) % word_size + 1) : 64;
                scores[last_block] = scores[last_block - 1] + chars_in_block -
                                     opt_static_cast<size_t>(HP_carry) + opt_static_cast<size_t>(HN_carry);
                // todo probably wrong types
                scores[last_block] =
                    static_cast<size_t>(static_cast<ptrdiff_t>(scores[last_block]) +
                                        advance_block(last_block, PM.get(last_block, *iter_s2)));
            }
        }

        for (; last_block >= first_block; --last_block) {
            /* in band if score <= k where score >= score_last - word_size + 1 */
            bool in_band_cond1 = scores[last_block] < max + word_size;

            /* in band if row <= max - score - len2 + len1 + i
             * if the condition is met for the first cell in the block, it
             * is met for all other cells in the blocks as well
             *
             * this uses a more loose condition similar to edlib:
             * https://github.com/Martinsos/edlib
             */
            ptrdiff_t cond = static_cast<ptrdiff_t>(max + 2 * word_size + row + len1 + 1) -
                             static_cast<ptrdiff_t>(scores[last_block] + 2 + s2.size());
            bool in_band_cond2 = static_cast<ptrdiff_t>(get_row_num(last_block)) <= cond;

            if (in_band_cond1 && in_band_cond2) break;
        }

        /* Band adjustment: first_block */
        for (; first_block <= last_block; ++first_block) {
            /* in band if score <= k where score >= score_last - word_size + 1 */
            bool in_band_cond1 = scores[first_block] < max + word_size;

            /* in band if row >= score - max - len2 + len1 + i
             * if this condition is met for the last cell in the block, it
             * is met for all other cells in the blocks as well
             */
            ptrdiff_t cond = static_cast<ptrdiff_t>(scores[first_block] + len1 + row) -
                             static_cast<ptrdiff_t>(max + s2.size());
            bool in_band_cond2 = static_cast<ptrdiff_t>(get_row_num(first_block)) >= cond;

            if (in_band_cond1 && in_band_cond2) break;
        }

        /* distance is larger than max, so band stops to exist */
        if (last_block < first_block) {
            res.dist = max + 1;
            return res;
        }

        RAPIDFUZZ_IF_CONSTEXPR (RecordBitRow) {
            if (row == stop_row) {
                auto& res_ = getBitRowRef(res);
                if (first_block == 0)
                    res_.prev_score = stop_row + 1;
                else {
                    /* count backwards to find score at last position in previous block */
                    size_t relevant_bits = std::min((first_block + 1) * 64, len1) % 64;
                    uint64_t mask = ~UINT64_C(0);
                    if (relevant_bits) mask >>= 64 - relevant_bits;

                    res_.prev_score = scores[first_block] + popcount(vecs[first_block].VN & mask) -
                                      popcount(vecs[first_block].VP & mask);
                }

                res_.first_block = first_block;
                res_.last_block = last_block;
                res_.vecs = std::move(vecs);

                /* unknown so make sure it is <= max */
                res_.dist = 0;
                return res;
            }
        }
    }

    res.dist = scores[words - 1];

    if (res.dist > max) res.dist = max + 1;

    return res;
}

/**
 * @brief one round of the diagonal transition algorithm: extends all paths with d - 1 edits by one edit
 *
 * prev and cur hold the furthest x on every diagonal k = x - y. The strings are accessed through a and b,
 * so the same function is used for the reverse search on the reversed strings.
 *
 * @param touched
 *   true once a point reached the last row or column. As long as this did not happen no neighbour can be
 *   outside of the matrix, so the bounds checks can be skipped.
 * @return the furthest x of this round
 */
template <typename InputIt1, typename InputIt2>
ptrdiff_t levenshtein_lv_round(const ptrdiff_t* prev, ptrdiff_t* cur, ptrdiff_t k_lo, ptrdiff_t k_hi,
                               ptrdiff_t len1, ptrdiff_t len2, InputIt1 a, InputIt2 b, bool& touched)
{
    constexpr ptrdiff_t invalid = std::numeric_limits<ptrdiff_t>::min() / 4;
    ptrdiff_t max_x = 0;

    if (!touched) {
        bool reached_end = false;
        for (ptrdiff_t k = k_lo; k <= k_hi; ++k) {
            /* substitution, deletion (x + 1) and insertion (y + 1) */
            ptrdiff_t x = std::max(std::max(prev[k] + 1, prev[k - 1] + 1), prev[k + 1]);
            /* the end of the diagonal depends on k only */
            size_t limit = static_cast<size_t>(std::min(len1, len2 + k) - x);
            size_t snake = common_prefix_length(a + x, b + (x - k), limit);
            reached_end |= (snake == limit);
            x += static_cast<ptrdiff_t>(snake);
            cur[k] = x;
            max_x = std::max(max_x, x);
        }
        touched = reached_end;
    }
    else {
        for (ptrdiff_t k = k_lo; k <= k_hi; ++k) {
            ptrdiff_t x = std::max(std::max(prev[k] + 1, prev[k - 1] + 1), prev[k + 1]);
            if (x < 0) {
                cur[k] = invalid;
                continue;
            }

            /* stay inside of the matrix */
            x = std::min(std::min(x, len1), len2 + k);
            size_t limit = static_cast<size_t>(std::min(len1, len2 + k) - x);
            x += static_cast<ptrdiff_t>(common_prefix_length(a + x, b + (x - k), limit));
            cur[k] = x;
            max_x = std::max(max_x, x);
        }
    }

    return max_x;
}

/**
 * @brief uniform Levenshtein distance using the bidirectional variant of the diagonal transition algorithm.
 *
 * A forward and a reverse search are advanced alternately (f0, r0, f1, r1, ...) until their wavefronts
 * cross on a diagonal. A crossing after d_f and d_r edits is a path with at most d_f + d_r edits, and
 * for an optimal path with D edits the wavefronts have to cross at the balanced split
 * (ceil(D / 2), floor(D / 2)). So the first crossing is the distance. Each search only needs about D / 2
 * edits, which halves the number of diagonals compared to the unidirectional version (D^2 / 4 instead of
 * D^2 / 2).
 */
template <typename InputIt1, typename InputIt2>
size_t levenshtein_landau_vishkin_bidirectional(const Range<InputIt1>& s1, const Range<InputIt2>& s2,
                                                size_t max)
{
    using Char1 = iter_value_t<InputIt1>;
    using Char2 = iter_value_t<InputIt2>;

    if (abs_diff(s1.size(), s2.size()) > max) return max + 1;
    max = std::min(max, std::max(s1.size(), s2.size()));

    const ptrdiff_t len1 = static_cast<ptrdiff_t>(s1.size());
    const ptrdiff_t len2 = static_cast<ptrdiff_t>(s2.size());
    const ptrdiff_t delta = len1 - len2;
    constexpr ptrdiff_t invalid = std::numeric_limits<ptrdiff_t>::min() / 4;

    /* the reverse search is a forward search on the reversed strings */
    std::vector<Char1> rev1(s1.size());
    std::vector<Char2> rev2(s2.size());
    std::reverse_copy(s1.begin(), s1.end(), rev1.begin());
    std::reverse_copy(s2.begin(), s2.end(), rev2.begin());

    /* every search only needs to find about half of the edits */
    const ptrdiff_t max_rounds = static_cast<ptrdiff_t>(max / 2) + 1;
    const ptrdiff_t half = max_rounds + 2;
    const size_t width = static_cast<size_t>(2 * half + 3);
    std::vector<ptrdiff_t> buffer(4 * width, invalid);
    /* prev holds the latest wavefront after a round, since the buffers are swapped at its end */
    ptrdiff_t* prev_f = buffer.data() + half + 1;
    ptrdiff_t* cur_f = prev_f + width;
    ptrdiff_t* prev_r = cur_f + width;
    ptrdiff_t* cur_r = prev_r + width;
    /* the substitution of the virtual cell before the first one reaches (0, 0) */
    prev_f[0] = -1;
    prev_r[0] = -1;

    bool touched_f = false;
    bool touched_r = false;
    ptrdiff_t max_f = 0;
    ptrdiff_t max_r = 0;
    ptrdiff_t klo_f = 0, khi_f = 0, klo_r = 0, khi_r = 0;

    /* the wavefronts cross, when a point of the forward search is at or behind a point of the reverse
     * search on the same diagonal. A diagonal k of the forward search is diagonal delta - k for the
     * reverse search */
    auto cross = [&]() {
        ptrdiff_t lo = std::max(klo_f, delta - khi_r);
        ptrdiff_t hi = std::min(khi_f, delta - klo_r);
        for (ptrdiff_t k = lo; k <= hi; ++k) {
            if (prev_f[k] + prev_r[delta - k] >= len1) return true;
        }
        return false;
    };

    for (ptrdiff_t d = 0; d <= max_rounds; ++d) {
        /* diagonals outside of [-len2, len1] are outside of the matrix */
        const ptrdiff_t k_lo = std::max(-d, -len2);
        const ptrdiff_t k_hi = std::min(d, len1);

        klo_f = k_lo;
        khi_f = k_hi;
        max_f =
            levenshtein_lv_round(prev_f, cur_f, k_lo, k_hi, len1, len2, s1.begin(), s2.begin(), touched_f);
        std::swap(prev_f, cur_f);
        /* forward d edits against reverse d - 1 edits */
        if (d > 0 && max_f + max_r >= len1 && cross()) {
            size_t dist = static_cast<size_t>(2 * d - 1);
            return (dist <= max) ? dist : max + 1;
        }

        klo_r = k_lo;
        khi_r = k_hi;
        max_r =
            levenshtein_lv_round(prev_r, cur_r, k_lo, k_hi, len1, len2, rev1.data(), rev2.data(), touched_r);
        std::swap(prev_r, cur_r);
        /* forward d edits against reverse d edits */
        if (max_f + max_r >= len1 && cross()) {
            size_t dist = static_cast<size_t>(2 * d);
            return (dist <= max) ? dist : max + 1;
        }
    }

    return max + 1;
}

/**
 * The diagonal transition algorithm is only faster than the bit-parallel algorithms for few differences.
 * So it is only used when the score cutoff limits the number of differences to a small fraction of the
 * length, where it was measured to be faster than the banded bit-parallel algorithm even when the
 * distance is above the cutoff. It uses direct comparisons of the characters, which are only fast for
 * pointers to the same integral type. Wider characters make the bit-parallel algorithm slower, so more
 * differences are allowed for them.
 *
 * @return true when dist was calculated
 */
template <typename InputIt1, typename InputIt2>
rapidfuzz::rf_enable_if_t<use_word_compare<InputIt1, InputIt2>::value, bool>
levenshtein_try_landau_vishkin(const Range<InputIt1>& s1, const Range<InputIt2>& s2, size_t score_cutoff,
                               size_t& dist)
{
    constexpr size_t min_len = 256;
    if (std::min(s1.size(), s2.size()) < min_len) return false;

    size_t budget = std::max(s1.size(), s2.size()) / (sizeof(iter_value_t<InputIt1>) == 1 ? 150 : 80);
    if (score_cutoff > budget) return false;

    /* a distance above score_cutoff is returned as score_cutoff + 1 */
    dist = levenshtein_landau_vishkin_bidirectional(s1, s2, score_cutoff);
    return true;
}

template <typename InputIt1, typename InputIt2>
rapidfuzz::rf_enable_if_t<!use_word_compare<InputIt1, InputIt2>::value, bool>
levenshtein_try_landau_vishkin(const Range<InputIt1>&, const Range<InputIt2>&, size_t, size_t&)
{
    return false;
}

template <typename InputIt1, typename InputIt2>
size_t uniform_levenshtein_distance(const BlockPatternMatchVector& block, Range<InputIt1> s1,
                                    Range<InputIt2> s2, size_t score_cutoff, size_t score_hint)
{
    /* upper bound */
    score_cutoff = std::min(score_cutoff, std::max(s1.size(), s2.size()));
    if (score_hint < 31) score_hint = 31;

    // when no differences are allowed a direct comparision is sufficient
    if (score_cutoff == 0) return s1 != s2;

    if (score_cutoff < abs_diff(s1.size(), s2.size())) return score_cutoff + 1;

    // important to catch, since this causes block to be empty -> raises exception on access
    if (s1.empty()) return (s2.size() <= score_cutoff) ? s2.size() : score_cutoff + 1;

    /* do this first, since we can not remove any affix in encoded form
     * todo actually we could at least remove the common prefix and just shift the band
     */
    if (score_cutoff >= 4) {
        // todo could safe up to 25% even without max when ignoring irrelevant paths
        // in the upper and lower corner
        size_t full_band = std::min(s1.size(), 2 * score_cutoff + 1);

        if (s1.size() < 65)
            return levenshtein_hyrroe2003<false, false>(block, s1.size(), s2, score_cutoff).dist;
        else if (full_band <= 64)
            return levenshtein_hyrroe2003_small_band(block, s1.size(), s2, score_cutoff);

        /* the band has to be at least as wide as the length difference, so the hint can not be smaller */
        score_hint = std::max(score_hint, abs_diff(s1.size(), s2.size()));

        while (score_hint < score_cutoff) {
            full_band = std::min(s1.size(), 2 * score_hint + 1);

            size_t score;
            if (full_band <= 64)
                score = levenshtein_hyrroe2003_small_band(block, s1.size(), s2, score_hint);
            else
                score = levenshtein_hyrroe2003_block<false, false>(block, s1.size(), s2, score_hint).dist;

            if (score <= score_hint) return score;

            if (std::numeric_limits<size_t>::max() / 2 < score_hint) break;

            score_hint *= 2;
        }

        return levenshtein_hyrroe2003_block<false, false>(block, s1.size(), s2, score_cutoff).dist;
    }

    /* common affix does not effect Levenshtein distance */
    remove_common_affix(s1, s2);
    if (s1.empty() || s2.empty()) return s1.size() + s2.size();

    return levenshtein_mbleven2018(s1, s2, score_cutoff);
}

template <typename InputIt1, typename InputIt2>
size_t uniform_levenshtein_distance(Range<InputIt1> s1, Range<InputIt2> s2, size_t score_cutoff,
                                    size_t score_hint)
{
    /* Swapping the strings so the second string is shorter */
    if (s1.size() < s2.size()) return uniform_levenshtein_distance(s2, s1, score_cutoff, score_hint);

    /* upper bound */
    score_cutoff = std::min(score_cutoff, std::max(s1.size(), s2.size()));
    if (score_hint < 31) score_hint = 31;

    // when no differences are allowed a direct comparision is sufficient
    if (score_cutoff == 0) return s1 != s2;

    // at least length difference insertions/deletions required
    if (score_cutoff < (s1.size() - s2.size())) return score_cutoff + 1;

    /* common affix does not effect Levenshtein distance */
    remove_common_affix(s1, s2);
    if (s1.empty() || s2.empty()) return s1.size() + s2.size();

    if (score_cutoff < 4) return levenshtein_mbleven2018(s1, s2, score_cutoff);

    // todo could safe up to 25% even without score_cutoff when ignoring irrelevant paths
    // in the upper and lower corner
    size_t full_band = std::min(s1.size(), 2 * score_cutoff + 1);

    /* when the short strings has less then 65 elements Hyyrös' algorithm can be used */
    if (s2.size() < 65)
        return levenshtein_hyrroe2003<false, false>(PatternMatchVector(s2), s2.size(), s1, score_cutoff).dist;
    else if (full_band <= 64)
        return levenshtein_hyrroe2003_small_band<false>(s1, s2, score_cutoff).dist;
    else {
        size_t lv_dist = 0;
        if (levenshtein_try_landau_vishkin(s1, s2, score_cutoff, lv_dist)) return lv_dist;

        BlockPatternMatchVector PM(s1);
        while (score_hint < score_cutoff) {
            // todo use small band implementation if possible
            size_t score = levenshtein_hyrroe2003_block<false, false>(PM, s1.size(), s2, score_hint).dist;

            if (score <= score_hint) return score;

            if (std::numeric_limits<size_t>::max() / 2 < score_hint) break;

            score_hint *= 2;
        }

        return levenshtein_hyrroe2003_block<false, false>(PM, s1.size(), s2, score_cutoff).dist;
    }
}

/**
 * @brief recover alignment from bitparallel Levenshtein matrix
 */
template <typename InputIt1, typename InputIt2>
void recover_alignment(Editops& editops, const Range<InputIt1>& s1, const Range<InputIt2>& s2,
                       const LevenshteinResult<true, false>& matrix, size_t src_pos, size_t dest_pos,
                       size_t editop_pos)
{
    size_t dist = matrix.dist;
    size_t col = s1.size();
    size_t row = s2.size();

    while (row && col) {
        /* Deletion */
        if (matrix.VP.test_bit(row - 1, col - 1)) {
            assert(dist > 0);
            dist--;
            col--;
            editops[editop_pos + dist].type = EditType::Delete;
            editops[editop_pos + dist].src_pos = col + src_pos;
            editops[editop_pos + dist].dest_pos = row + dest_pos;
        }
        else {
            row--;

            /* Insertion */
            if (row && matrix.VN.test_bit(row - 1, col - 1)) {
                assert(dist > 0);
                dist--;
                editops[editop_pos + dist].type = EditType::Insert;
                editops[editop_pos + dist].src_pos = col + src_pos;
                editops[editop_pos + dist].dest_pos = row + dest_pos;
            }
            /* Match/Mismatch */
            else {
                col--;

                /* Replace (Matches are not recorded) */
                if (s1[col] != s2[row]) {
                    assert(dist > 0);
                    dist--;
                    editops[editop_pos + dist].type = EditType::Replace;
                    editops[editop_pos + dist].src_pos = col + src_pos;
                    editops[editop_pos + dist].dest_pos = row + dest_pos;
                }
            }
        }
    }

    while (col) {
        dist--;
        col--;
        editops[editop_pos + dist].type = EditType::Delete;
        editops[editop_pos + dist].src_pos = col + src_pos;
        editops[editop_pos + dist].dest_pos = row + dest_pos;
    }

    while (row) {
        dist--;
        row--;
        editops[editop_pos + dist].type = EditType::Insert;
        editops[editop_pos + dist].src_pos = col + src_pos;
        editops[editop_pos + dist].dest_pos = row + dest_pos;
    }
}

template <typename InputIt1, typename InputIt2>
void levenshtein_align(Editops& editops, const Range<InputIt1>& s1, const Range<InputIt2>& s2,
                       size_t max = std::numeric_limits<size_t>::max(), size_t src_pos = 0,
                       size_t dest_pos = 0, size_t editop_pos = 0)
{
    /* upper bound */
    max = std::min(max, std::max(s1.size(), s2.size()));
    size_t full_band = std::min(s1.size(), 2 * max + 1);

    LevenshteinResult<true, false> matrix;
    if (s1.empty() || s2.empty())
        matrix.dist = s1.size() + s2.size();
    else if (s1.size() <= 64)
        matrix = levenshtein_hyrroe2003<true, false>(PatternMatchVector(s1), s1.size(), s2);
    else if (full_band <= 64)
        matrix = levenshtein_hyrroe2003_small_band<true>(s1, s2, max);
    else
        matrix = levenshtein_hyrroe2003_block<true, false>(BlockPatternMatchVector(s1), s1.size(), s2, max);

    assert(matrix.dist <= max);
    if (matrix.dist != 0) {
        if (editops.size() == 0) editops.resize(matrix.dist);

        recover_alignment(editops, s1, s2, matrix, src_pos, dest_pos, editop_pos);
    }
}

template <typename InputIt2>
LevenshteinResult<false, true> levenshtein_row(const BlockPatternMatchVector& PM, size_t len1,
                                               const Range<InputIt2>& s2, size_t max, size_t stop_row)
{
    return levenshtein_hyrroe2003_block<false, true>(PM, len1, s2, max, stop_row);
}

template <typename InputIt1, typename InputIt2>
size_t levenshtein_distance(const Range<InputIt1>& s1, const Range<InputIt2>& s2,
                            LevenshteinWeightTable weights = {1, 1, 1},
                            size_t score_cutoff = std::numeric_limits<size_t>::max(),
                            size_t score_hint = std::numeric_limits<size_t>::max())
{
    if (weights.insert_cost == weights.delete_cost) {
        /* when insertions + deletions operations are free there can not be any edit distance */
        if (weights.insert_cost == 0) return 0;

        /* uniform Levenshtein multiplied with the common factor */
        if (weights.insert_cost == weights.replace_cost) {
            // score_cutoff can make use of the common divisor of the three weights
            size_t new_score_cutoff = ceil_div(score_cutoff, weights.insert_cost);
            size_t new_score_hint = ceil_div(score_hint, weights.insert_cost);
            size_t distance = uniform_levenshtein_distance(s1, s2, new_score_cutoff, new_score_hint);
            distance *= weights.insert_cost;
            return (distance <= score_cutoff) ? distance : score_cutoff + 1;
        }
    }

    /*
     * when replace_cost >= insert_cost + delete_cost no substitutions are performed
     * (a substitution can always be replaced by a deletion + insertion),
     * so the distance only depends on the length of the LCS
     */
    if (weights.replace_cost >= weights.insert_cost + weights.delete_cost) {
        size_t lcs_cutoff = levenshtein_no_replace_lcs_cutoff(s1.size(), s2.size(), weights, score_cutoff);
        size_t lcs_sim = lcs_seq_similarity(s1, s2, lcs_cutoff);
        return levenshtein_no_replace_dist(s1.size(), s2.size(), lcs_sim, weights, score_cutoff);
    }

    return generalized_levenshtein_distance(s1, s2, weights, score_cutoff);
}

struct HirschbergPos {
    size_t left_score;
    size_t right_score;
    size_t s1_mid;
    size_t s2_mid;
};

/**
 * @param max initial upper bound for the distance. When the distance is larger, the bound is doubled until
 * it is large enough, so max only affects the runtime and not the result.
 */
template <typename InputIt1, typename InputIt2>
HirschbergPos find_hirschberg_pos(const Range<InputIt1>& s1, const Range<InputIt2>& s2,
                                  size_t max = std::numeric_limits<size_t>::max())
{
    assert(s1.size() > 1);
    assert(s2.size() > 1);

    size_t left_size = s2.size() / 2;
    size_t right_size = s2.size() - left_size;
    size_t s1_len = s1.size();

    /* the pattern match vectors do not depend on max, so they are reused when max needs to be increased */
    BlockPatternMatchVector PM_left(s1);
    BlockPatternMatchVector PM_right(s1.reversed());
    auto s2_rev = s2.reversed();

    // todo: we could avoid this allocation by counting up the right score twice
    // not sure whats faster though
    std::vector<size_t> right_scores;

    /* upper bound of the distance, so there is no need for a larger band */
    size_t upper_bound = std::max(s1_len, s2.size());

    while (true) {
        max = std::min(max, upper_bound);

        HirschbergPos hpos = {};
        hpos.s2_mid = left_size;
        size_t best_score = std::numeric_limits<size_t>::max();

        auto right_row = levenshtein_row(PM_right, s1_len, s2_rev, max, right_size - 1);
        if (right_row.dist > max) {
            max *= 2;
            continue;
        }

        auto left_row = levenshtein_row(PM_left, s1_len, s2, max, left_size - 1);
        if (left_row.dist > max) {
            max *= 2;
            continue;
        }

        size_t right_first_pos = right_row.first_block * 64;
        size_t right_last_pos = std::min(s1_len, right_row.last_block * 64 + 64);

        right_scores.assign(right_last_pos - right_first_pos + 1, 0);
        assume(right_scores.size() != 0);
        assume(right_scores.data() != nullptr);
        right_scores[0] = right_row.prev_score;

        for (size_t i = right_first_pos; i < right_last_pos; ++i) {
            size_t col_pos = i % 64;
            size_t col_word = i / 64;
            uint64_t col_mask = UINT64_C(1) << col_pos;

            right_scores[i - right_first_pos + 1] = right_scores[i - right_first_pos];
            right_scores[i - right_first_pos + 1] -= bool(right_row.vecs[col_word].VN & col_mask);
            right_scores[i - right_first_pos + 1] += bool(right_row.vecs[col_word].VP & col_mask);
        }

        auto left_first_pos = left_row.first_block * 64;
        auto left_last_pos = std::min(s1_len, left_row.last_block * 64 + 64);

        size_t left_score = left_row.prev_score;
        // take boundary into account
        if (s1_len >= left_first_pos + right_first_pos) {
            size_t right_index = s1_len - left_first_pos - right_first_pos;
            if (right_index < right_scores.size()) {
                best_score = right_scores[right_index] + left_score;
                hpos.left_score = left_score;
                hpos.right_score = right_scores[right_index];
                hpos.s1_mid = left_first_pos;
            }
        }

        for (size_t i = left_first_pos; i < left_last_pos; ++i) {
            size_t col_pos = i % 64;
            size_t col_word = i / 64;
            uint64_t col_mask = UINT64_C(1) << col_pos;

            left_score -= bool(left_row.vecs[col_word].VN & col_mask);
            left_score += bool(left_row.vecs[col_word].VP & col_mask);

            if (s1_len < i + 1 + right_first_pos) continue;

            size_t right_index = s1_len - i - 1 - right_first_pos;
            if (right_index >= right_scores.size()) continue;

            if (right_scores[right_index] + left_score < best_score) {
                best_score = right_scores[right_index] + left_score;
                hpos.left_score = left_score;
                hpos.right_score = right_scores[right_index];
                hpos.s1_mid = i + 1;
            }
        }

        if (best_score > max) {
            max *= 2;
            continue;
        }

        assert(levenshtein_distance(s1, s2) == best_score);
        return hpos;
    }
}

template <typename InputIt1, typename InputIt2>
void levenshtein_align_hirschberg(Editops& editops, Range<InputIt1> s1, Range<InputIt2> s2,
                                  size_t src_pos = 0, size_t dest_pos = 0, size_t editop_pos = 0,
                                  size_t max = std::numeric_limits<size_t>::max(), bool max_is_guess = false)
{
    /* prefix and suffix are no-ops, which do not need to be added to the editops */
    StringAffix affix = remove_common_affix(s1, s2);
    src_pos += affix.prefix_len;
    dest_pos += affix.prefix_len;

    max = std::min(max, std::max(s1.size(), s2.size()));
    size_t full_band = std::min(s1.size(), 2 * max + 1);

    size_t matrix_size = 2 * full_band * s2.size() / 8;
    if (s1.size() < 65 || s2.size() < 10) {
        /* a band does not help for tiny inputs, so a guess is not required */
        levenshtein_align(editops, s1, s2, std::max(s1.size(), s2.size()), src_pos, dest_pos, editop_pos);
    }
    else if (!max_is_guess && matrix_size < 1024 * 1024) {
        levenshtein_align(editops, s1, s2, max, src_pos, dest_pos, editop_pos);
    }
    /* Hirschbergs algorithm */
    else {
        auto hpos = find_hirschberg_pos(s1, s2, max);

        if (editops.size() == 0) editops.resize(hpos.left_score + hpos.right_score);

        levenshtein_align_hirschberg(editops, s1.subseq(0, hpos.s1_mid), s2.subseq(0, hpos.s2_mid), src_pos,
                                     dest_pos, editop_pos, hpos.left_score);
        levenshtein_align_hirschberg(editops, s1.subseq(hpos.s1_mid), s2.subseq(hpos.s2_mid),
                                     src_pos + hpos.s1_mid, dest_pos + hpos.s2_mid,
                                     editop_pos + hpos.left_score, hpos.right_score);
    }
}

class Levenshtein : public DistanceBase<Levenshtein, size_t, 0, std::numeric_limits<int64_t>::max(),
                                        LevenshteinWeightTable> {
    friend DistanceBase<Levenshtein, size_t, 0, std::numeric_limits<int64_t>::max(), LevenshteinWeightTable>;
    friend NormalizedMetricBase<Levenshtein, LevenshteinWeightTable>;

    template <typename InputIt1, typename InputIt2>
    static size_t maximum(const Range<InputIt1>& s1, const Range<InputIt2>& s2,
                          LevenshteinWeightTable weights)
    {
        return levenshtein_maximum(s1.size(), s2.size(), weights);
    }

    template <typename InputIt1, typename InputIt2>
    static size_t _distance(const Range<InputIt1>& s1, const Range<InputIt2>& s2,
                            LevenshteinWeightTable weights, size_t score_cutoff, size_t score_hint)
    {
        return levenshtein_distance(s1, s2, weights, score_cutoff, score_hint);
    }
};

template <typename InputIt1, typename InputIt2>
Editops uniform_levenshtein_editops(const Range<InputIt1>& s1, const Range<InputIt2>& s2, size_t score_hint)
{
    Editops editops;
    if (score_hint < 31) score_hint = 31;

    size_t max = std::max(s1.size(), s2.size());
    /* A useful score_hint is only used as a guess for the band, which Hirschbergs algorithm grows when it
     * is too small. A hint close to the maximum is ignored, since it saves too little runtime. For short
     * strings the full matrix is faster than searching for the band, so the hint must be much smaller
     * (and is ignored below full_matrix_len). Below pre_pass_len calculating the distance first is faster
     * than guessing. The constants are based on benchmarks. */
    static constexpr size_t full_matrix_len = 256;
    static constexpr size_t short_len = 1000;
    static constexpr size_t pre_pass_len = 750;
    size_t hint_ratio = max < short_len ? 8 : 2;
    bool max_is_guess = false;
    if (max >= full_matrix_len && score_hint <= (max - 1) / hint_ratio) {
        if (max < pre_pass_len) {
            /* the real distance is cheap to find for short strings, so there is no need to guess it */
            max = Levenshtein::distance(s1, s2, {1, 1, 1}, max, score_hint);
        }
        else {
            max = score_hint;
            max_is_guess = true;
        }
    }

    levenshtein_align_hirschberg(editops, s1, s2, 0, 0, 0, max, max_is_guess);

    editops.set_src_len(s1.size());
    editops.set_dest_len(s2.size());
    return editops;
}

/**
 * @brief Alignment for arbitrary weights using the full Wagner-Fischer matrix (O(len1 * len2) memory).
 *
 * When several alignments are optimal, matches are preferred over deletions, deletions over insertions and
 * insertions over replacements. Operations with a cost of 0 are recorded like any other operation, so the
 * number of editops is not necessarily the distance.
 */
template <typename InputIt1, typename InputIt2>
Editops generalized_levenshtein_editops(Range<InputIt1> s1, Range<InputIt2> s2,
                                        LevenshteinWeightTable weights)
{
    const size_t ins = weights.insert_cost;
    const size_t del = weights.delete_cost;
    const size_t rep = weights.replace_cost;

    const size_t src_len = s1.size();
    const size_t dest_len = s2.size();

    /* common affix does not effect the alignment */
    size_t prefix = remove_common_prefix(s1, s2);
    remove_common_suffix(s1, s2);

    const size_t len1 = s1.size();
    const size_t len2 = s2.size();
    const size_t cols = len2 + 1;

    /* D(i, j) = cost of turning s1[:i] into s2[:j] */
    std::vector<size_t> D((len1 + 1) * cols);
    for (size_t j = 0; j <= len2; ++j)
        D[j] = j * ins;

    for (size_t i = 1; i <= len1; ++i) {
        D[i * cols] = i * del;
        for (size_t j = 1; j <= len2; ++j) {
            size_t diag = D[(i - 1) * cols + j - 1] + ((s1[i - 1] == s2[j - 1]) ? 0 : rep);
            size_t cur = std::min(D[(i - 1) * cols + j] + del, D[i * cols + j - 1] + ins);
            D[i * cols + j] = std::min(cur, diag);
        }
    }

    Editops editops;
    size_t i = len1;
    size_t j = len2;
    while (i && j) {
        size_t cur = D[i * cols + j];
        if (s1[i - 1] == s2[j - 1] && cur == D[(i - 1) * cols + j - 1]) {
            --i;
            --j;
        }
        else if (cur == D[(i - 1) * cols + j] + del) {
            --i;
            editops.push_back(EditOp(EditType::Delete, i + prefix, j + prefix));
        }
        else if (cur == D[i * cols + j - 1] + ins) {
            --j;
            editops.push_back(EditOp(EditType::Insert, i + prefix, j + prefix));
        }
        else {
            --i;
            --j;
            editops.push_back(EditOp(EditType::Replace, i + prefix, j + prefix));
        }
    }

    while (i) {
        --i;
        editops.push_back(EditOp(EditType::Delete, i + prefix, j + prefix));
    }

    while (j) {
        --j;
        editops.push_back(EditOp(EditType::Insert, i + prefix, j + prefix));
    }

    /* the alignment was recovered from the end to the start */
    editops = editops.reverse();
    editops.set_src_len(src_len);
    editops.set_dest_len(dest_len);
    return editops;
}

template <typename InputIt1, typename InputIt2>
Editops levenshtein_editops(const Range<InputIt1>& s1, const Range<InputIt2>& s2,
                            LevenshteinWeightTable weights, size_t score_hint)
{
    /* a replacement is never cheaper than a deletion + insertion, so only insertions/deletions are used */
    if (weights.replace_cost >= weights.insert_cost + weights.delete_cost)
        return lcs_seq_editops(s1, s2, score_hint);

    /* uniform weights behave like the unweighted Levenshtein distance */
    if (weights.insert_cost == weights.delete_cost && weights.insert_cost == weights.replace_cost)
        return uniform_levenshtein_editops(s1, s2, score_hint);

    return generalized_levenshtein_editops(s1, s2, weights);
}

} // namespace detail
} // namespace rapidfuzz

#include <limits>
#include <memory>

namespace rapidfuzz {

/** @defgroup Levenshtein Levenshtein */

/**
 * @brief Overload taking the sequences as iterator ranges `[first1, last1)` and `[first2, last2)`.
 * @ingroup Levenshtein
 */
template <typename InputIt1, typename InputIt2>
size_t levenshtein_distance(InputIt1 first1, InputIt1 last1, InputIt2 first2, InputIt2 last2,
                            LevenshteinWeightTable weights = {1, 1, 1},
                            size_t score_cutoff = std::numeric_limits<size_t>::max(),
                            size_t score_hint = std::numeric_limits<size_t>::max())
{
    return detail::Levenshtein::distance(first1, last1, first2, last2, weights, score_cutoff, score_hint);
}

/**
 * @brief Calculates the Levenshtein distance.
 *
 * @ingroup Levenshtein
 * @tparam Sentence1 sequence type with begin() and end()
 * @tparam Sentence2 sequence type with begin() and end()
 * @param s1 first sequence
 * @param s2 second sequence
 * @param weights Operation costs in the form `{insert_cost, delete_cost, replace_cost}`. Default is {1, 1,
 * 1}.
 * @param score_cutoff Maximum distance that is of interest. If the distance is larger, `score_cutoff + 1` is
 * returned instead. Default is the maximum value, which deactivates this behaviour.
 * @param score_hint Expected result. Only used to select a faster implementation, never changes the result.
 * Default deactivates this behaviour.
 * @return distance between s1 and s2
 */
template <typename Sentence1, typename Sentence2>
size_t levenshtein_distance(const Sentence1& s1, const Sentence2& s2,
                            LevenshteinWeightTable weights = {1, 1, 1},
                            size_t score_cutoff = std::numeric_limits<size_t>::max(),
                            size_t score_hint = std::numeric_limits<size_t>::max())
{
    return detail::Levenshtein::distance(s1, s2, weights, score_cutoff, score_hint);
}

/**
 * @brief Overload taking the sequences as iterator ranges `[first1, last1)` and `[first2, last2)`.
 * @ingroup Levenshtein
 */
template <typename InputIt1, typename InputIt2>
size_t levenshtein_similarity(InputIt1 first1, InputIt1 last1, InputIt2 first2, InputIt2 last2,
                              LevenshteinWeightTable weights = {1, 1, 1}, size_t score_cutoff = 0,
                              size_t score_hint = 0)
{
    return detail::Levenshtein::similarity(first1, last1, first2, last2, weights, score_cutoff, score_hint);
}

/**
 * @brief Calculates the Levenshtein similarity.
 *
 * @ingroup Levenshtein
 * @tparam Sentence1 sequence type with begin() and end()
 * @tparam Sentence2 sequence type with begin() and end()
 * @param s1 first sequence
 * @param s2 second sequence
 * @param weights Operation costs in the form `{insert_cost, delete_cost, replace_cost}`. Default is {1, 1,
 * 1}.
 * @param score_cutoff Minimum similarity that is of interest. If the similarity is lower, 0 is returned
 * instead. Default is 0, which deactivates this behaviour.
 * @param score_hint Expected result. Only used to select a faster implementation, never changes the result.
 * Default deactivates this behaviour.
 * @return similarity between s1 and s2
 */
template <typename Sentence1, typename Sentence2>
size_t levenshtein_similarity(const Sentence1& s1, const Sentence2& s2,
                              LevenshteinWeightTable weights = {1, 1, 1}, size_t score_cutoff = 0,
                              size_t score_hint = 0)
{
    return detail::Levenshtein::similarity(s1, s2, weights, score_cutoff, score_hint);
}

/**
 * @brief Overload taking the sequences as iterator ranges `[first1, last1)` and `[first2, last2)`.
 * @ingroup Levenshtein
 */
template <typename InputIt1, typename InputIt2>
double levenshtein_normalized_distance(InputIt1 first1, InputIt1 last1, InputIt2 first2, InputIt2 last2,
                                       LevenshteinWeightTable weights = {1, 1, 1}, double score_cutoff = 1.0,
                                       double score_hint = 1.0)
{
    return detail::Levenshtein::normalized_distance(first1, last1, first2, last2, weights, score_cutoff,
                                                    score_hint);
}

/**
 * @brief Calculates the normalized Levenshtein distance as a double between 0.0 (identical) and 1.0
 * (completely different).
 *
 * @ingroup Levenshtein
 * @tparam Sentence1 sequence type with begin() and end()
 * @tparam Sentence2 sequence type with begin() and end()
 * @param s1 first sequence
 * @param s2 second sequence
 * @param weights Operation costs in the form `{insert_cost, delete_cost, replace_cost}`. Default is {1, 1,
 * 1}.
 * @param score_cutoff Score threshold as a float between 0 and 1.0. For a distance > score_cutoff 1.0 is
 * returned instead. Default is 1.0, which deactivates this behaviour.
 * @param score_hint Expected result. Only used to select a faster implementation, never changes the result.
 * Default deactivates this behaviour.
 * @return normalized distance between s1 and s2
 */
template <typename Sentence1, typename Sentence2>
double levenshtein_normalized_distance(const Sentence1& s1, const Sentence2& s2,
                                       LevenshteinWeightTable weights = {1, 1, 1}, double score_cutoff = 1.0,
                                       double score_hint = 1.0)
{
    return detail::Levenshtein::normalized_distance(s1, s2, weights, score_cutoff, score_hint);
}

/**
 * @brief Overload taking the sequences as iterator ranges `[first1, last1)` and `[first2, last2)`.
 * @ingroup Levenshtein
 */
template <typename InputIt1, typename InputIt2>
double levenshtein_normalized_similarity(InputIt1 first1, InputIt1 last1, InputIt2 first2, InputIt2 last2,
                                         LevenshteinWeightTable weights = {1, 1, 1},
                                         double score_cutoff = 0.0, double score_hint = 0.0)
{
    return detail::Levenshtein::normalized_similarity(first1, last1, first2, last2, weights, score_cutoff,
                                                      score_hint);
}

/**
 * @brief Calculates the normalized Levenshtein similarity as a double between 0.0 (completely different)
 * and 1.0 (identical).
 *
 * @ingroup Levenshtein
 * @tparam Sentence1 sequence type with begin() and end()
 * @tparam Sentence2 sequence type with begin() and end()
 * @param s1 first sequence
 * @param s2 second sequence
 * @param weights Operation costs in the form `{insert_cost, delete_cost, replace_cost}`. Default is {1, 1,
 * 1}.
 * @param score_cutoff Score threshold as a float between 0 and 1.0. For a similarity < score_cutoff 0.0 is
 * returned instead. Default is 0.0, which deactivates this behaviour.
 * @param score_hint Expected result. Only used to select a faster implementation, never changes the result.
 * Default deactivates this behaviour.
 * @return normalized similarity between s1 and s2
 */
template <typename Sentence1, typename Sentence2>
double levenshtein_normalized_similarity(const Sentence1& s1, const Sentence2& s2,
                                         LevenshteinWeightTable weights = {1, 1, 1},
                                         double score_cutoff = 0.0, double score_hint = 0.0)
{
    return detail::Levenshtein::normalized_similarity(s1, s2, weights, score_cutoff, score_hint);
}

/**
 * @brief Overload taking the sequences as iterator ranges `[first1, last1)` and `[first2, last2)`.
 * @ingroup Levenshtein
 */
template <typename InputIt1, typename InputIt2>
Editops levenshtein_editops(InputIt1 first1, InputIt1 last1, InputIt2 first2, InputIt2 last2,
                            LevenshteinWeightTable weights = {1, 1, 1},
                            size_t score_hint = std::numeric_limits<size_t>::max())
{
    return detail::levenshtein_editops(detail::make_range(first1, last1), detail::make_range(first2, last2),
                                       weights, score_hint);
}

/**
 * @brief Calculates the edit operations that turn s1 into s2.
 *
 * @ingroup Levenshtein
 * @tparam Sentence1 sequence type with begin() and end()
 * @tparam Sentence2 sequence type with begin() and end()
 * @param s1 first sequence
 * @param s2 second sequence
 * @param weights Operation costs in the form `{insert_cost, delete_cost, replace_cost}`. Default is {1, 1,
 * 1}. The number of operations is only the distance for the default weights, otherwise the distance is
 * the sum of the weights of the operations. Weights that are neither uniform nor make replacements
 * pointless (replace_cost >= insert_cost + delete_cost) use a quadratic time and memory implementation.
 * @param score_hint Expected result. Only used to select a faster implementation, never changes the result.
 * Default deactivates this behaviour.
 * @return edit operations required to turn s1 into s2
 */
template <typename Sentence1, typename Sentence2>
Editops levenshtein_editops(const Sentence1& s1, const Sentence2& s2,
                            LevenshteinWeightTable weights = {1, 1, 1},
                            size_t score_hint = std::numeric_limits<size_t>::max())
{
    return detail::levenshtein_editops(detail::make_range(s1), detail::make_range(s2), weights, score_hint);
}

#ifdef RAPIDFUZZ_SIMD
namespace experimental {
template <int MaxLen>
struct MultiLevenshteinShort : public detail::MultiDistanceBase<MultiLevenshteinShort<MaxLen>, size_t, 0,
                                                                std::numeric_limits<int64_t>::max()> {
private:
    friend detail::MultiDistanceBase<MultiLevenshteinShort<MaxLen>, size_t, 0,
                                     std::numeric_limits<int64_t>::max()>;
    friend detail::MultiNormalizedMetricBase<MultiLevenshteinShort<MaxLen>, size_t>;

    using VecType = typename std::conditional<
        MaxLen == 8, uint8_t,
        typename std::conditional<MaxLen == 16, uint16_t,
                                  typename std::conditional<MaxLen == 32, uint32_t, uint64_t>::type>::type>::
        type;

public:
    explicit MultiLevenshteinShort(size_t count, LevenshteinWeightTable aWeights = {1, 1, 1})
        : storage(count), weights(aWeights)
    {
        str_lens.resize(result_count());
        str_masks.resize(result_count());
        bool uniform =
            weights.insert_cost == weights.delete_cost && weights.insert_cost == weights.replace_cost;
        bool no_replace = weights.replace_cost >= weights.insert_cost + weights.delete_cost;
        if (!uniform && !no_replace) throw std::invalid_argument("unsupported weights");
    }

    /**
     * @brief get minimum size required for result vectors passed into
     * - distance
     * - similarity
     * - normalized_distance
     * - normalized_similarity
     *
     * @return minimum vector size
     */
    size_t result_count() const
    {
        return storage.result_count();
    }

    template <typename Sentence1>
    void insert(const Sentence1& s1_)
    {
        insert(detail::to_begin(s1_), detail::to_end(s1_));
    }

    template <typename InputIt1>
    void insert(InputIt1 first1, InputIt1 last1)
    {
        size_t len = static_cast<size_t>(std::distance(first1, last1));
        size_t idx = storage.insert(first1, last1);
        str_lens[idx] = static_cast<VecType>(len);
        /* mask used when computing D[m,j] in the paper 10^(m-1). Empty strings are not handled by it */
        str_masks[idx] = len ? static_cast<VecType>(UINT64_C(1) << (len - 1)) : static_cast<VecType>(0);
        this->track_len(len);
    }

private:
    template <typename InputIt2>
    void _distance(size_t* scores, size_t score_count, const detail::Range<InputIt2>& s2,
                   size_t score_cutoff = std::numeric_limits<size_t>::max()) const
    {
        if (score_count < result_count())
            throw std::invalid_argument("scores has to have >= result_count() elements");

        auto scores_ = detail::MutableRange<size_t>(scores, score_count);

        /* no substitutions are performed -> only the LCS is relevant */
        if (weights.replace_cost >= weights.insert_cost + weights.delete_cost) {
            RAPIDFUZZ_IF_CONSTEXPR (MaxLen == 8)
                detail::lcs_simd<uint8_t>(scores_, storage.PM, s2, 0);
            else RAPIDFUZZ_IF_CONSTEXPR (MaxLen == 16)
                detail::lcs_simd<uint16_t>(scores_, storage.PM, s2, 0);
            else RAPIDFUZZ_IF_CONSTEXPR (MaxLen == 32)
                detail::lcs_simd<uint32_t>(scores_, storage.PM, s2, 0);
            else RAPIDFUZZ_IF_CONSTEXPR (MaxLen == 64)
                detail::lcs_simd<uint64_t>(scores_, storage.PM, s2, 0);

            for (size_t i = 0; i < score_count; ++i)
                scores[i] = detail::levenshtein_no_replace_dist(static_cast<size_t>(str_lens[i]), s2.size(),
                                                                scores[i], weights, score_cutoff);
            return;
        }

        /* uniform Levenshtein multiplied with the common factor */
        if (weights.insert_cost == 0) {
            for (size_t i = 0; i < score_count; ++i)
                scores[i] = 0;
            return;
        }

        size_t new_score_cutoff = detail::ceil_div(score_cutoff, weights.insert_cost);
        detail::levenshtein_hyrroe2003_simd<VecType>(scores_, storage.PM, str_lens.data(), str_masks.data(),
                                                     s2, new_score_cutoff);

        if (weights.insert_cost != 1) {
            for (size_t i = 0; i < score_count; ++i) {
                size_t dist = scores[i] * weights.insert_cost;
                scores[i] = (dist <= score_cutoff) ? dist : score_cutoff + 1;
            }
        }
    }

    size_t length_best_score(size_t len1, size_t len2) const
    {
        return (len1 > len2) ? (len1 - len2) * weights.delete_cost : (len2 - len1) * weights.insert_cost;
    }

    size_t length_maximum(size_t len1, size_t len2) const
    {
        return detail::levenshtein_maximum(len1, len2, weights);
    }

    template <typename InputIt2>
    size_t maximum(size_t s1_idx, const detail::Range<InputIt2>& s2) const
    {
        return length_maximum(str_lens[s1_idx], s2.size());
    }

    size_t get_input_count() const noexcept
    {
        return storage.input_count;
    }

    detail::MultiShortPatternStorage<MaxLen> storage;
    std::vector<VecType> str_lens;
    std::vector<VecType> str_masks;
    LevenshteinWeightTable weights;
};

struct MultiLevenshteinLong
    : public detail::MultiDistanceBase<MultiLevenshteinLong, size_t, 0, std::numeric_limits<int64_t>::max()> {
private:
    friend detail::MultiDistanceBase<MultiLevenshteinLong, size_t, 0, std::numeric_limits<int64_t>::max()>;
    friend detail::MultiNormalizedMetricBase<MultiLevenshteinLong, size_t>;

public:
    MultiLevenshteinLong(size_t count, size_t longest_len, LevenshteinWeightTable aWeights = {1, 1, 1})
        : scorer(count, longest_len), weights(aWeights)
    {
        bool uniform =
            weights.insert_cost == weights.delete_cost && weights.insert_cost == weights.replace_cost;
        if (!uniform) throw std::invalid_argument("unsupported weights");
    }

    size_t result_count() const
    {
        return scorer.result_count();
    }

    template <typename Sentence1>
    void insert(const Sentence1& s1_)
    {
        insert(detail::to_begin(s1_), detail::to_end(s1_));
    }

    template <typename InputIt1>
    void insert(InputIt1 first1, InputIt1 last1)
    {
        scorer.insert(first1, last1);
        str_lens.push_back(static_cast<size_t>(std::distance(first1, last1)));
        this->track_len(str_lens.back());
    }

private:
    template <typename InputIt2>
    void _distance(size_t* scores, size_t score_count, const detail::Range<InputIt2>& s2,
                   size_t score_cutoff = std::numeric_limits<size_t>::max()) const
    {
        if (score_count < result_count())
            throw std::invalid_argument("scores has to have >= result_count() elements");

        if (weights.insert_cost == 0) {
            std::fill(scores, scores + get_input_count(), 0);
            return;
        }

        size_t new_score_cutoff = detail::ceil_div(score_cutoff, weights.insert_cost);
        scorer.for_each_group(scores, score_count,
                              [&](size_t* group_scores, const detail::BlockPatternMatchVector& PM,
                                  size_t word_offset, size_t words, const size_t* lens1) {
                                  detail::levenshtein_simd_blockwise(group_scores, PM, word_offset, words,
                                                                     lens1, s2, new_score_cutoff);
                              });

        if (weights.insert_cost != 1) {
            for (size_t i = 0; i < get_input_count(); ++i) {
                size_t dist = scores[i] * weights.insert_cost;
                scores[i] = (dist <= score_cutoff) ? dist : score_cutoff + 1;
            }
        }
    }

    size_t length_best_score(size_t len1, size_t len2) const
    {
        return (len1 > len2) ? (len1 - len2) * weights.delete_cost : (len2 - len1) * weights.insert_cost;
    }

    size_t length_maximum(size_t len1, size_t len2) const
    {
        return detail::levenshtein_maximum(len1, len2, weights);
    }

    template <typename InputIt2>
    size_t maximum(size_t s1_idx, const detail::Range<InputIt2>& s2) const
    {
        return length_maximum(str_lens[s1_idx], s2.size());
    }

    size_t get_input_count() const noexcept
    {
        return str_lens.size();
    }

    std::vector<size_t> str_lens;
    detail::MultiLongPatternStorage scorer;
    LevenshteinWeightTable weights;
};

template <int MaxCutoff>
struct MultiLevenshteinSmallBand
    : public detail::MultiDistanceBase<MultiLevenshteinSmallBand<MaxCutoff>, size_t, 0,
                                       std::numeric_limits<int64_t>::max()> {
    static_assert(MaxCutoff == 3 || MaxCutoff == 7 || MaxCutoff == 15, "MaxCutoff has to be 3, 7 or 15");

private:
    friend detail::MultiDistanceBase<MultiLevenshteinSmallBand<MaxCutoff>, size_t, 0,
                                     std::numeric_limits<int64_t>::max()>;
    friend detail::MultiNormalizedMetricBase<MultiLevenshteinSmallBand<MaxCutoff>, size_t>;

    using Lane =
        typename std::conditional<MaxCutoff == 3, uint8_t,
                                  typename std::conditional<MaxCutoff == 7, uint16_t, uint32_t>::type>::type;
    using Storage = detail::MultiSmallBandStorage<Lane>;

public:
    static constexpr size_t max_score_cutoff = static_cast<size_t>(MaxCutoff);
    static constexpr size_t batch_size = Storage::batch_size;

    MultiLevenshteinSmallBand(size_t count, size_t longest_len, LevenshteinWeightTable aWeights = {1, 1, 1})
        : storage(count, longest_len), weights(aWeights)
    {
        bool uniform =
            weights.insert_cost == weights.delete_cost && weights.insert_cost == weights.replace_cost;
        if (!uniform) throw std::invalid_argument("unsupported weights");
    }

    size_t result_count() const
    {
        return storage.result_count();
    }

    template <typename Sentence1>
    void insert(const Sentence1& s1_)
    {
        insert(detail::to_begin(s1_), detail::to_end(s1_));
    }

    template <typename InputIt1>
    void insert(InputIt1 first1, InputIt1 last1)
    {
        storage.insert(first1, last1);
        this->track_len(static_cast<size_t>(std::distance(first1, last1)));
    }

private:
    template <typename InputIt2>
    void _distance(size_t* scores, size_t score_count, const detail::Range<InputIt2>& s2,
                   size_t score_cutoff = std::numeric_limits<size_t>::max()) const
    {
        if (score_count < result_count())
            throw std::invalid_argument("scores has to have >= result_count() elements");

        if (storage.pos != storage.input_count)
            throw std::logic_error("MultiLevenshteinSmallBand requires all announced strings to be inserted");

        if (weights.insert_cost == 0) {
            std::fill(scores, scores + get_input_count(), 0);
            return;
        }

        const size_t max = detail::ceil_div(score_cutoff, weights.insert_cost);
        if (max > max_score_cutoff)
            throw std::invalid_argument(
                "score_cutoff has to be <= MaxCutoff * insert_cost for MultiLevenshteinSmallBand");

        storage.for_each_batch(scores, [&](size_t* batch_scores, const detail::SmallBandBatch<Lane>& batch) {
            detail::levenshtein_simd_narrow_band<Lane>(batch_scores, batch, s2, max);
            if (batch.has_short) detail::levenshtein_simd_narrow_short<Lane>(batch_scores, batch, s2, max);
        });

        if (weights.insert_cost != 1) {
            for (size_t i = 0; i < get_input_count(); ++i) {
                size_t dist = scores[i] * weights.insert_cost;
                scores[i] = (dist <= score_cutoff) ? dist : score_cutoff + 1;
            }
        }
    }

    size_t length_best_score(size_t len1, size_t len2) const
    {
        return (len1 > len2) ? (len1 - len2) * weights.delete_cost : (len2 - len1) * weights.insert_cost;
    }

    size_t length_maximum(size_t len1, size_t len2) const
    {
        return detail::levenshtein_maximum(len1, len2, weights);
    }

    template <typename InputIt2>
    size_t maximum(size_t s1_idx, const detail::Range<InputIt2>& s2) const
    {
        return length_maximum(storage.str_lens[s1_idx], s2.size());
    }

    size_t get_input_count() const noexcept
    {
        return storage.input_count;
    }

    Storage storage;
    LevenshteinWeightTable weights;
};
} /* namespace experimental */
#endif /* RAPIDFUZZ_SIMD */

/**
 * @brief Cached version of the Levenshtein scorer: stores the preprocessed first sequence, so it can be
 * compared with many sequences faster.
 *
 * Calling the member functions does not modify the object, so an instance can be shared between threads.
 *
 * @ingroup Levenshtein
 * @tparam CharT1 character type of the stored sequence
 */
template <typename CharT1>
struct CachedLevenshtein : public detail::CachedDistanceBase<CachedLevenshtein<CharT1>, size_t, 0,
                                                             std::numeric_limits<int64_t>::max()> {
    /**
     * @brief Overload taking the first sequence as iterator range `[first1, last1)`.
     */
    template <typename InputIt1>
    CachedLevenshtein(InputIt1 first1, InputIt1 last1, LevenshteinWeightTable aWeights = {1, 1, 1})
        : s1(first1, last1), PM(detail::make_range(first1, last1)), weights(aWeights)
    {}

    /**
     * @brief Preprocesses the first sequence.
     * @tparam Sentence1 sequence type with begin() and end()
     * @param s1_ sequence that is compared with the sequences passed to the member functions
     * @param aWeights Operation costs in the form `{insert_cost, delete_cost, replace_cost}`. Default is {1,
     * 1, 1}.
     */
    template <typename Sentence1>
    explicit CachedLevenshtein(const Sentence1& s1_, LevenshteinWeightTable aWeights = {1, 1, 1})
        : CachedLevenshtein(detail::to_begin(s1_), detail::to_end(s1_), aWeights)
    {}

private:
    friend detail::CachedDistanceBase<CachedLevenshtein<CharT1>, size_t, 0,
                                      std::numeric_limits<int64_t>::max()>;
    friend detail::CachedNormalizedMetricBase<CachedLevenshtein<CharT1>>;

    template <typename InputIt2>
    size_t maximum(const detail::Range<InputIt2>& s2) const
    {
        return detail::levenshtein_maximum(s1.size(), s2.size(), weights);
    }

    template <typename InputIt2>
    size_t _distance(const detail::Range<InputIt2>& s2, size_t score_cutoff, size_t score_hint) const
    {
        if (weights.insert_cost == weights.delete_cost) {
            /* when insertions + deletions operations are free there can not be any edit distance */
            if (weights.insert_cost == 0) return 0;

            /* uniform Levenshtein multiplied with the common factor */
            if (weights.insert_cost == weights.replace_cost) {
                // max can make use of the common divisor of the three weights
                size_t new_score_cutoff = detail::ceil_div(score_cutoff, weights.insert_cost);
                size_t new_score_hint = detail::ceil_div(score_hint, weights.insert_cost);
                size_t dist = detail::uniform_levenshtein_distance(PM, detail::make_range(s1), s2,
                                                                   new_score_cutoff, new_score_hint);
                dist *= weights.insert_cost;

                return (dist <= score_cutoff) ? dist : score_cutoff + 1;
            }
        }

        /* no substitutions are performed -> only the LCS is relevant */
        if (weights.replace_cost >= weights.insert_cost + weights.delete_cost) {
            size_t lcs_cutoff =
                detail::levenshtein_no_replace_lcs_cutoff(s1.size(), s2.size(), weights, score_cutoff);
            size_t lcs_sim = detail::lcs_seq_similarity(PM, detail::make_range(s1), s2, lcs_cutoff);
            return detail::levenshtein_no_replace_dist(s1.size(), s2.size(), lcs_sim, weights, score_cutoff);
        }

        return detail::generalized_levenshtein_distance(detail::make_range(s1), s2, weights, score_cutoff);
    }

    std::vector<CharT1> s1;
    detail::BlockPatternMatchVector PM;
    LevenshteinWeightTable weights;
};

#ifdef RAPIDFUZZ_DEDUCTION_GUIDES
template <typename Sentence1>
explicit CachedLevenshtein(const Sentence1& s1_, LevenshteinWeightTable aWeights = {1, 1, 1})
    -> CachedLevenshtein<char_type<Sentence1>>;

template <typename InputIt1>
CachedLevenshtein(InputIt1 first1, InputIt1 last1, LevenshteinWeightTable aWeights = {1, 1, 1})
    -> CachedLevenshtein<iter_value_t<InputIt1>>;
#endif

} // namespace rapidfuzz

#include <cstdint>

namespace rapidfuzz {
namespace detail {

struct OSAVecs {
    uint64_t VP;
    uint64_t VN;
};

/**
 * @brief vertical delta vectors of a single row of the OSA matrix, restricted to the blocks that are
 *        inside of the Ukkonen band
 */
struct OSABitRow {
    size_t first_block = 0;
    size_t last_block = 0;
    /* score of the cell directly above the first bit of first_block */
    size_t prev_score = 0;
    /* vectors of the blocks first_block ... last_block */
    std::vector<OSAVecs> vecs;
};

template <bool RecordMatrix, bool RecordBitRow>
struct OSAResult;

/* VP / VN of every row, which allows recovering the alignment */
template <>
struct OSAResult<true, false> {
    ShiftedBitMatrix<uint64_t> VP;
    ShiftedBitMatrix<uint64_t> VN;

    size_t dist;
};

/* VP / VN of a single row and the row before it. Both are required to find the middle of an alignment,
 * since a transposition can jump over a row */
template <>
struct OSAResult<false, true> {
    OSABitRow row;
    OSABitRow prev_row;

    size_t dist;
};

template <>
struct OSAResult<false, false> {
    size_t dist;
};

template <bool RecordMatrix, bool RecordBitRow>
OSAResult<true, false>& getOSAMatrixRef(OSAResult<RecordMatrix, RecordBitRow>& res)
{
#if RAPIDFUZZ_IF_CONSTEXPR_AVAILABLE
    return res;
#else
    // this is a hack since the compiler doesn't know early enough that
    // this is never called when the types differ.
    // On C++17 this properly uses if constexpr
    assert(RecordMatrix);
    return reinterpret_cast<OSAResult<true, false>&>(res);
#endif
}

template <bool RecordMatrix, bool RecordBitRow>
OSAResult<false, true>& getOSABitRowRef(OSAResult<RecordMatrix, RecordBitRow>& res)
{
#if RAPIDFUZZ_IF_CONSTEXPR_AVAILABLE
    return res;
#else
    assert(RecordBitRow);
    return reinterpret_cast<OSAResult<false, true>&>(res);
#endif
}

/**
 * @brief Bitparallel implementation of the OSA distance.
 *
 * This implementation requires the first string to have a length <= 64.
 * The algorithm used is described @cite hyrro_2002 and has a time complexity
 * of O(N). Comments and variable names in the implementation follow the
 * paper. This implementation is used internally when the strings are short enough
 *
 * @tparam CharT1 This is the char type of the first sentence
 * @tparam CharT2 This is the char type of the second sentence
 *
 * @param s1
 *   string to compare with s2 (for type info check Template parameters above)
 * @param s2
 *   string to compare with s1 (for type info check Template parameters above)
 *
 * @return returns the OSA distance between s1 and s2
 */
template <bool RecordMatrix, typename PM_Vec, typename InputIt2>
auto osa_hyrroe2003(const PM_Vec& PM, size_t len1, const Range<InputIt2>& s2,
                    size_t max = std::numeric_limits<size_t>::max()) -> OSAResult<RecordMatrix, false>
{
    /* VP is set to 1^m. Shifting by bitwidth would be undefined behavior */
    uint64_t VP = ~UINT64_C(0);
    uint64_t VN = 0;
    uint64_t D0 = 0;
    uint64_t PM_j_old = 0;
    assert(len1 != 0);

    OSAResult<RecordMatrix, false> res;
    res.dist = len1;
    RAPIDFUZZ_IF_CONSTEXPR (RecordMatrix) {
        auto& res_ = getOSAMatrixRef(res);
        res_.VP = ShiftedBitMatrix<uint64_t>(s2.size(), 1, ~UINT64_C(0));
        res_.VN = ShiftedBitMatrix<uint64_t>(s2.size(), 1, 0);
    }

    /* mask used when computing D[m,j] in the paper 10^(m-1) */
    uint64_t mask = UINT64_C(1) << (len1 - 1);

    /* Searching */
    size_t i = 0;
    for (const auto& ch : s2) {
        /* Step 1: Computing D0 */
        uint64_t PM_j = PM.get(0, ch);
        uint64_t TR = (((~D0) & PM_j) << 1) & PM_j_old;
        D0 = (((PM_j & VP) + VP) ^ VP) | PM_j | VN;
        D0 = D0 | TR;

        /* Step 2: Computing HP and HN */
        uint64_t HP = VN | ~(D0 | VP);
        uint64_t HN = D0 & VP;

        /* Step 3: Computing the value D[m,j] */
        res.dist += bool(HP & mask);
        res.dist -= bool(HN & mask);

        /* Step 4: Computing Vp and VN */
        HP = (HP << 1) | 1;
        HN = (HN << 1);

        VP = HN | ~(D0 | HP);
        VN = HP & D0;
        PM_j_old = PM_j;

        RAPIDFUZZ_IF_CONSTEXPR (RecordMatrix) {
            auto& res_ = getOSAMatrixRef(res);
            res_.VP[i][0] = VP;
            res_.VN[i][0] = VN;
        }
        ++i;
    }

    if (res.dist > max) res.dist = max + 1;

    return res;
}

#ifdef RAPIDFUZZ_SIMD
template <typename VecType, typename InputIt, int _lto_hack = RAPIDFUZZ_LTO_HACK>
void osa_hyrroe2003_simd(MutableRange<size_t> scores, const detail::BlockPatternMatchVector& block,
                         const VecType* s1_lengths, const VecType* s1_masks, const Range<InputIt>& s2,
                         size_t score_cutoff) noexcept
{
#    ifdef RAPIDFUZZ_AVX2
    using namespace simd_avx2;
#    elif defined(RAPIDFUZZ_NEON)
    using namespace simd_neon;
#    else
    using namespace simd_sse2;
#    endif
    static constexpr size_t alignment = native_simd<VecType>::alignment;
    static constexpr size_t vec_width = native_simd<VecType>::size;
    static constexpr size_t vecs = native_simd<uint64_t>::size;
    assert(block.size() % vecs == 0);

    native_simd<VecType> zero(VecType(0));
    native_simd<VecType> one(1);
    size_t result_index = 0;

    for (size_t cur_vec = 0; cur_vec < block.size(); cur_vec += vecs) {
        /* VP is set to 1^m */
        native_simd<VecType> VP(static_cast<VecType>(-1));
        native_simd<VecType> VN(VecType(0));
        native_simd<VecType> D0(VecType(0));
        native_simd<VecType> PM_j_old(VecType(0));

        native_simd<VecType> currDist(s1_lengths + result_index);
        /* mask used when computing D[m,j] in the paper 10^(m-1) */
        native_simd<VecType> mask(s1_masks + result_index);

        for (const auto& ch : s2) {
            /* Step 1: Computing D0 */
            native_simd<VecType> PM_j(block.get_row(cur_vec, ch));
            auto TR = (andnot(PM_j, D0) << 1) & PM_j_old;
            D0 = (((PM_j & VP) + VP) ^ VP) | PM_j | VN;
            D0 = D0 | TR;

            /* Step 2: Computing HP and HN */
            auto HP = VN | ~(D0 | VP);
            auto HN = D0 & VP;

            /* Step 3: Computing the value D[m,j] */
            currDist += andnot(one, (HP & mask) == zero);
            currDist -= andnot(one, (HN & mask) == zero);

            /* Step 4: Computing Vp and VN */
            HP = (HP << 1) | one;
            HN = (HN << 1);

            VP = HN | ~(D0 | HP);
            VN = HP & D0;
            PM_j_old = PM_j;
        }

        alignas(alignment) std::array<VecType, vec_width> distances;
        currDist.store(distances.data());

        /* the counters store the distance modulo 2^bits. It lies in [min_dist, min_dist + len1] and len1
         * always fits into VecType, so it can be restored from min_dist. Empty strings are not handled by the
         * counters */
        for (size_t i = 0; i < vec_width; ++i) {
            size_t len1 = static_cast<size_t>(s1_lengths[result_index]);
            size_t min_dist = abs_diff(len1, s2.size());
            size_t score = len1 ? min_dist + static_cast<size_t>(static_cast<VecType>(
                                                 distances[i] - static_cast<VecType>(min_dist)))
                                : s2.size();
            scores[result_index] = (score <= score_cutoff) ? score : score_cutoff + 1;
            result_index++;
        }
    }
}

/**
 * @brief OSA small band algorithm (see osa_hyrroe2003_small_band) for a group of
 * native_simd<uint64_t>::size strings. The band (2 * max + 1 <= 63 diagonals) fits into a single word per
 * string and the window of the band moves along s2 identically for all lanes. Only the tracking of the
 * score in the last row depends on the length of the string of a lane.
 *
 * Requires max <= 31 and len1 > max for all active lanes.
 */
template <typename InputIt2>
void osa_simd_small_band(size_t* dists, const BlockPatternMatchVector& PM, size_t word_offset, size_t words,
                         const size_t* lens1, const bool* active, const Range<InputIt2>& s2, size_t max)
{
#    ifdef RAPIDFUZZ_AVX2
    using namespace simd_avx2;
#    elif defined(RAPIDFUZZ_NEON)
    using namespace simd_neon;
#    else
    using namespace simd_sse2;
#    endif
    static constexpr size_t lanes = native_simd<uint64_t>::size;
    static constexpr bool extended_ascii_only =
        BlockPatternMatchVector::extended_ascii_only<iter_value_t<InputIt2>>();

    const size_t n = s2.size();

    /* the lanes use the diagonal to track the score until column len1 - max and the last row afterwards */
    std::array<uint64_t, lanes> switch_col_, break_score_, failed_;
    size_t min_switch_col = n;
    for (size_t j = 0; j < lanes; ++j) {
        if (active[j]) {
            switch_col_[j] = lens1[j] - max;
            break_score_[j] = 2 * max + n - lens1[j];
            failed_[j] = 0;
            min_switch_col = std::min<size_t>(min_switch_col, lens1[j] - max);
        }
        else {
            switch_col_[j] = 0;
            break_score_[j] = 0;
            failed_[j] = ~UINT64_C(0);
        }
    }

    const native_simd<uint64_t> switch_col(switch_col_.data());
    const native_simd<uint64_t> break_score(break_score_.data());
    native_simd<uint64_t> failed(failed_.data());
    native_simd<uint64_t> horizontal_mask(static_cast<uint64_t>(0));
    const native_simd<uint64_t> zero(static_cast<uint64_t>(0));
    const native_simd<uint64_t> horizontal_start(UINT64_C(1) << 62);
    const native_simd<uint64_t> max_v(static_cast<uint64_t>(max));

    native_simd<uint64_t> VP(~UINT64_C(0) << (64 - max - 1));
    native_simd<uint64_t> VN(zero);
    /* D0 and PM of the previous row (in the frame of the previous row) */
    native_simd<uint64_t> D0_old(zero);
    native_simd<uint64_t> PM_old(zero);

    struct Column {
        native_simd<uint64_t> D0, HP, HN;
    };

    auto column = [&](size_t i) -> Column {
        const auto ch = s2[i];
        ptrdiff_t start_pos = static_cast<ptrdiff_t>(max) + 1 - 64 + static_cast<ptrdiff_t>(i);

        /* Step 1: Computing D0 */
        native_simd<uint64_t> X(zero);
        if (start_pos < 0) {
            const uint64_t* PM_block = PM.get_row(word_offset, ch);
            X = native_simd<uint64_t>(PM_block) << static_cast<int>(-start_pos);
        }
        else {
            size_t word = static_cast<size_t>(start_pos) / 64;
            int word_pos = static_cast<int>(static_cast<size_t>(start_pos) % 64);

            if (word < words) {
                const uint64_t* PM_row = nullptr;
                RAPIDFUZZ_IF_CONSTEXPR (extended_ascii_only) PM_row = PM.get_row(word_offset, ch);

                const uint64_t* PM_block =
                    extended_ascii_only ? PM_row + word * lanes : PM.get_row(word_offset + word * lanes, ch);
                X = native_simd<uint64_t>(PM_block) >> word_pos;

                if (word + 1 < words && word_pos != 0) {
                    const uint64_t* PM_block2 = extended_ascii_only
                                                    ? PM_row + (word + 1) * lanes
                                                    : PM.get_row(word_offset + (word + 1) * lanes, ch);
                    X |= native_simd<uint64_t>(PM_block2) << (64 - word_pos);
                }
            }
        }
        /* transposition: the previous row is shifted by one bit relative to the current one */
        native_simd<uint64_t> TR = andnot(X << 1, D0_old) & (PM_old >> 1);

        native_simd<uint64_t> D0 = (((X & VP) + VP) ^ VP) | X | VN | TR;

        /* Step 2: Computing HP and HN */
        native_simd<uint64_t> HP = VN | ~(D0 | VP);
        native_simd<uint64_t> HN = D0 & VP;

        /* Step 4: Computing Vp and VN */
        VP = HN | ~((D0 >> 1) | HP);
        VN = (D0 >> 1) & HP;
        D0_old = D0;
        PM_old = X;
        return {D0, HP, HN};
    };

    auto all_failed = [&]() {
        std::array<uint64_t, lanes> failed_arr;
        failed.storeu(failed_arr.data());
        bool all = true;
        for (size_t j = 0; j < lanes; ++j)
            all &= failed_arr[j] != 0;
        return all;
    };

    /* Phase 1: all lanes track the diagonal. The score of a lane is max + i - (number of columns, where
     * the top bit of D0 is set). It never decreases in this phase, so it is enough to check it every few
     * columns. */
    size_t i = 0;
    const size_t phase1_end = std::min(min_switch_col, n);
    native_simd<uint64_t> diag_sum(zero);
    while (i < phase1_end) {
        size_t block_end = std::min(phase1_end, i + 8);
        for (; i < block_end; ++i)
            diag_sum += column(i).D0 >> 63;

        native_simd<uint64_t> curr = max_v + native_simd<uint64_t>(static_cast<uint64_t>(i)) - diag_sum;
        failed |= curr > break_score;
        if (all_failed()) break;
    }
    native_simd<uint64_t> curr_dist = max_v + native_simd<uint64_t>(static_cast<uint64_t>(i)) - diag_sum;
    failed |= curr_dist > break_score;

    /* Phase 2: the lanes switch from the diagonal to the last row at different columns */
    if (!all_failed()) {
        for (; i < n; ++i) {
            auto c = column(i);

            const native_simd<uint64_t> col(static_cast<uint64_t>(i));
            horizontal_mask |= (switch_col == col) & horizontal_start;
            native_simd<uint64_t> on_diagonal = switch_col > col;

            curr_dist += ((~c.D0) >> 63) & on_diagonal;
            curr_dist -= ~((c.HP & horizontal_mask) == zero);
            curr_dist += ~((c.HN & horizontal_mask) == zero);
            horizontal_mask = horizontal_mask >> 1;

            failed |= curr_dist > break_score;
            if ((i & 7) == 7 && all_failed()) break;
        }
    }

    std::array<uint64_t, lanes> failed_res, dist_;
    failed.storeu(failed_res.data());
    curr_dist.storeu(dist_.data());
    for (size_t j = 0; j < lanes; ++j) {
        if (!active[j]) continue;
        dists[j] = (!failed_res[j] && dist_[j] <= max) ? static_cast<size_t>(dist_[j]) : max + 1;
    }
}

/**
 * @brief blockwise OSA distance of a group of native_simd<uint64_t>::size strings (one per lane) against
 * s2. See MultiLongPatternStorage for the layout of the bitvectors.
 *
 * Instead of tracking the score of the last bit of every string, the distance is calculated from the
 * vertical deltas in the final column: D[m][n] = D[0][n] + sum(VP) - sum(VN).
 *
 * The Ukkonen band only depends on the diagonals, which are the same for all lanes, so all lanes process
 * the same blocks in every column. Strings which differ by more than max in length are ignored.
 *
 * @param dists   result array with `lanes` elements. Receives the distance for every lane, or max + 1 when
 *                it exceeds max
 */
template <typename InputIt2>
void osa_simd_blockwise(size_t* dists, const BlockPatternMatchVector& PM, size_t word_offset, size_t words,
                        const size_t* lens1, const Range<InputIt2>& s2, size_t max)
{
#    ifdef RAPIDFUZZ_AVX2
    using namespace simd_avx2;
#    elif defined(RAPIDFUZZ_NEON)
    using namespace simd_neon;
#    else
    using namespace simd_sse2;
#    endif
    static constexpr size_t lanes = native_simd<uint64_t>::size;
    static constexpr ptrdiff_t word_size = 64;
    static constexpr bool extended_ascii_only =
        BlockPatternMatchVector::extended_ascii_only<iter_value_t<InputIt2>>();

    const size_t len2 = s2.size();
    const ptrdiff_t n = static_cast<ptrdiff_t>(len2);

    /* the band is the union of the diagonals [lo, hi] (column - row), that can be part of a path with at
     * most max edits, of all lanes */
    ptrdiff_t band_lo = 0;
    ptrdiff_t band_hi = 0;
    bool any_active = false;
    bool active[lanes];

    for (size_t j = 0; j < lanes; ++j) {
        size_t m = lens1[j];
        active[j] = false;
        if (m == 0) {
            dists[j] = (len2 <= max) ? len2 : max + 1;
            continue;
        }

        dists[j] = max + 1;
        size_t k = std::min(max, std::max(m, len2));
        if (abs_diff(m, len2) > k) continue;

        active[j] = true;
        ptrdiff_t delta = n - static_cast<ptrdiff_t>(m);
        ptrdiff_t half = static_cast<ptrdiff_t>((k - abs_diff(m, len2)) / 2);
        ptrdiff_t lo = std::min<ptrdiff_t>(0, delta) - half;
        ptrdiff_t hi = std::max<ptrdiff_t>(0, delta) + half;
        band_lo = any_active ? std::min(band_lo, lo) : lo;
        band_hi = any_active ? std::max(band_hi, hi) : hi;
        any_active = true;
    }

    if (!any_active) return;

    /* small band optimization: the band fits into a single word */
    if (max <= 31) {
        bool small_band = true;
        for (size_t j = 0; j < lanes; ++j)
            if (active[j] && lens1[j] <= max) small_band = false;

        if (small_band) {
            osa_simd_small_band(dists, PM, word_offset, words, lens1, active, s2, max);
            return;
        }
    }

    std::vector<uint64_t> VP(words * lanes, ~UINT64_C(0));
    std::vector<uint64_t> VN(words * lanes, 0);
    /* D0 and PM of the previous row of every block. They are required for transpositions */
    std::vector<uint64_t> D0s(words * lanes, 0);
    std::vector<uint64_t> PMs(words * lanes, 0);

    /* T is the score D[64 * first_block][column] of the row above the first block of the band */
    std::array<uint64_t, lanes> T;
    T.fill(0);
    size_t first_block = 0;

    const native_simd<uint64_t> one(static_cast<uint64_t>(1));

    auto iter_s2 = s2.begin();
    for (ptrdiff_t col = 1; col <= n; ++col, ++iter_s2) {
        /* band in bit indices (row - 1) */
        ptrdiff_t first_bit = col - band_hi - 1;
        ptrdiff_t last_bit = col - band_lo - 1;
        size_t new_first = first_bit > 0 ? static_cast<size_t>(first_bit / word_size) : 0;
        size_t last_block = std::min(words - 1, static_cast<size_t>(last_bit / word_size));

        /* the band left the matrix, so the distance is larger than max for all lanes */
        if (new_first >= words) return;

        /* the blocks above the band do not change anymore. Move their score into T */
        for (; first_block < new_first; ++first_block) {
            auto vp = popcount(native_simd<uint64_t>(&VP[first_block * lanes]));
            auto vn = popcount(native_simd<uint64_t>(&VN[first_block * lanes]));
            for (size_t j = 0; j < lanes; ++j)
                T[j] += static_cast<uint64_t>(vp[j]) - static_cast<uint64_t>(vn[j]);
        }
        for (size_t j = 0; j < lanes; ++j)
            T[j] += 1;

        native_simd<uint64_t> HP_carry = one;
        native_simd<uint64_t> HN_carry(static_cast<uint64_t>(0));
        const uint64_t* PM_row = nullptr;
        RAPIDFUZZ_IF_CONSTEXPR (extended_ascii_only) PM_row = PM.get_row(word_offset, *iter_s2);
        auto get_PM_block = [&](size_t block) {
            return extended_ascii_only ? PM_row + block * lanes
                                       : PM.get_row(word_offset + block * lanes, *iter_s2);
        };

        /* a transposition can cross a block boundary. The bit that is shifted into the first block of the
         * band comes from the block above it, which is not part of the band anymore. */
        native_simd<uint64_t> TR_carry(static_cast<uint64_t>(0));
        if (first_block > 0) {
            native_simd<uint64_t> PM_prev(get_PM_block(first_block - 1));
            native_simd<uint64_t> D0_prev(&D0s[(first_block - 1) * lanes]);
            TR_carry = andnot(PM_prev, D0_prev) >> 63;
        }

        for (size_t block = first_block; block <= last_block; ++block) {
            const uint64_t* PM_block = get_PM_block(block);

            native_simd<uint64_t> VP_b(&VP[block * lanes]);
            native_simd<uint64_t> VN_b(&VN[block * lanes]);

            /* Step 1: Computing D0 */
            native_simd<uint64_t> PM_b(PM_block);
            native_simd<uint64_t> X = PM_b | HN_carry;
            native_simd<uint64_t> D0 = (((X & VP_b) + VP_b) ^ VP_b) | X | VN_b;

            /* transposition */
            native_simd<uint64_t> D0_old(&D0s[block * lanes]);
            native_simd<uint64_t> PM_old(&PMs[block * lanes]);
            native_simd<uint64_t> TR_bits = andnot(PM_b, D0_old);
            D0 = D0 | (((TR_bits << 1) | TR_carry) & PM_old);
            TR_carry = TR_bits >> 63;
            D0.storeu(&D0s[block * lanes]);
            PM_b.storeu(&PMs[block * lanes]);

            /* Step 2: Computing HP and HN */
            native_simd<uint64_t> HP = VN_b | ~(D0 | VP_b);
            native_simd<uint64_t> HN = D0 & VP_b;

            native_simd<uint64_t> HP_carry_next = HP >> 63;
            native_simd<uint64_t> HN_carry_next = HN >> 63;

            /* Step 4: Computing VP and VN */
            HP = (HP << 1) | HP_carry;
            HN = (HN << 1) | HN_carry;
            HP_carry = HP_carry_next;
            HN_carry = HN_carry_next;

            (HN | ~(D0 | HP)).storeu(&VP[block * lanes]);
            (HP & D0).storeu(&VN[block * lanes]);
        }
    }

    for (size_t j = 0; j < lanes; ++j) {
        size_t m = lens1[j];
        if (!active[j]) continue;

        uint64_t dist = T[j];
        for (size_t block = first_block; block < words; ++block) {
            size_t bits = (m > block * 64) ? std::min<size_t>(64, m - block * 64) : 0;
            if (bits == 0) break;
            uint64_t mask = (bits == 64) ? ~UINT64_C(0) : ((UINT64_C(1) << bits) - 1);
            dist += popcount(VP[block * lanes + j] & mask);
            dist -= popcount(VN[block * lanes + j] & mask);
        }
        dists[j] = (dist <= max) ? static_cast<size_t>(dist) : max + 1;
    }
}
#endif

/**
 * @brief Bitparallel OSA distance for bands that fit into a single word (2 * max + 1 <= 64).
 *
 * The band slides along the diagonal, so bit k of every vector in row i refers to the position
 * i + k + max + 1 - 64 in s1. This requires s1 to be the shorter string with s1.size() > max.
 * To combine values of the previous row with the current row the vectors of the previous row
 * have to be shifted by one bit, since the band moved by one position.
 */
template <typename InputIt2>
size_t osa_hyrroe2003_small_band(const BlockPatternMatchVector& PM, size_t len1, const Range<InputIt2>& s2,
                                 size_t max)
{
    static constexpr bool extended_ascii_only =
        BlockPatternMatchVector::extended_ascii_only<iter_value_t<InputIt2>>();

    assert(2 * max + 1 <= 64);
    assert(len1 > max);
    if (max < abs_diff(len1, s2.size())) return max + 1;

    /* only the first max + 1 cells of the first row are part of the band */
    uint64_t VP = ~UINT64_C(0) << (64 - max - 1);
    uint64_t VN = 0;
    /* D0 and PM of the previous row (in the frame of the previous row) */
    uint64_t D0_old = 0;
    uint64_t PM_old = 0;

    const size_t words = PM.size();
    size_t currDist = max;
    uint64_t diagonal_mask = UINT64_C(1) << 63;
    uint64_t horizontal_mask = UINT64_C(1) << 62;
    ptrdiff_t start_pos = static_cast<ptrdiff_t>(max) + 1 - 64;

    /* score can decrease along the horizontal, but not along the diagonal */
    const size_t break_score = 2 * max + s2.size() - len1;
    const size_t diagonal_rows = len1 - max;

    auto iter_s2 = s2.begin();
    for (size_t i = 0; i < s2.size(); ++i, ++iter_s2, ++start_pos) {
        const auto& ch = *iter_s2;
        /* Step 1: Computing D0 */
        uint64_t PM_j = 0;
        if (start_pos < 0) {
            PM_j = PM.get(0, ch) << (-start_pos);
        }
        else {
            size_t word = static_cast<size_t>(start_pos) / 64;
            size_t word_pos = static_cast<size_t>(start_pos) % 64;

            const uint64_t* PM_row = PM.get_row(word, ch);
            PM_j = PM_row[0] >> word_pos;

            if (word + 1 < words && word_pos != 0) {
                bool same_row = extended_ascii_only || (word + 1) % BlockPatternMatchVector::group_size != 0;
                PM_j |= (same_row ? PM_row[1] : PM.get(word + 1, ch)) << (64 - word_pos);
            }
        }

        /* transposition: the previous row is shifted by one bit relative to the current one */
        uint64_t TR = (~D0_old & (PM_j << 1)) & (PM_old >> 1);

        uint64_t X = PM_j;
        uint64_t D0 = (((X & VP) + VP) ^ VP) | X | VN | TR;

        /* Step 2: Computing HP and HN */
        uint64_t HP = VN | ~(D0 | VP);
        uint64_t HN = D0 & VP;

        /* Step 3: Computing the value D[m,j] */
        if (i < diagonal_rows) {
            currDist += !bool(D0 & diagonal_mask);
        }
        else {
            currDist += bool(HP & horizontal_mask);
            currDist -= bool(HN & horizontal_mask);
            horizontal_mask >>= 1;
        }

        if (currDist > break_score) return max + 1;

        /* Step 4: Computing Vp and VN */
        VP = HN | ~((D0 >> 1) | HP);
        VN = (D0 >> 1) & HP;
        D0_old = D0;
        PM_old = PM_j;
    }

    return (currDist <= max) ? currDist : max + 1;
}

/**
 * @brief Blockwise bitparallel OSA distance restricted to the Ukkonen band.
 *
 * Only the blocks which can contain a cell with a score <= max are calculated. This requires s1 to be
 * the shorter string.
 */
template <bool RecordMatrix, bool RecordBitRow, typename InputIt2>
auto osa_hyrroe2003_block(const BlockPatternMatchVector& PM, size_t len1, const Range<InputIt2>& s2,
                          size_t max = std::numeric_limits<size_t>::max(),
                          size_t stop_row = std::numeric_limits<size_t>::max())
    -> OSAResult<RecordMatrix, RecordBitRow>
{
    static constexpr bool extended_ascii_only =
        BlockPatternMatchVector::extended_ascii_only<iter_value_t<InputIt2>>();

    OSAResult<RecordMatrix, RecordBitRow> res;
    if (max < abs_diff(len1, s2.size())) {
        res.dist = max + 1;
        return res;
    }

    /* upper bound */
    max = std::min(max, std::max(len1, s2.size()));

    struct Row {
        uint64_t VP;
        uint64_t VN;
        uint64_t D0;
        uint64_t PM;

        Row() : VP(~UINT64_C(0)), VN(0), D0(0), PM(0)
        {}
    };

    const size_t word_size = sizeof(uint64_t) * 8;
    const size_t words = PM.size();
    const uint64_t Last = UINT64_C(1) << ((len1 - 1) % word_size);

    std::vector<Row> vecs(words);
    std::vector<size_t> scores(words);
    for (size_t i = 0; i < words - 1; ++i)
        scores[i] = (i + 1) * word_size;
    scores[words - 1] = len1;

    RAPIDFUZZ_IF_CONSTEXPR (RecordMatrix) {
        auto& res_ = getOSAMatrixRef(res);
        size_t full_band = std::min(len1, 2 * max + 1);
        /* The band conditions below are loose (they keep up to 2 additional words on the right and the
         * block granularity adds up to 2 more), so the band is up to 4 words wider than the exact
         * band. */
        size_t full_band_words = std::min(words, full_band / word_size + 5);
        res_.VP = ShiftedBitMatrix<uint64_t>(s2.size(), full_band_words, ~UINT64_C(0));
        res_.VN = ShiftedBitMatrix<uint64_t>(s2.size(), full_band_words, 0);
    }

    /* first_block is the index of the first block in Ukkonen band. */
    size_t first_block = 0;
    /* last_block is the index of the last block in Ukkonen band. */
    size_t last_block =
        std::min(words, ceil_div(std::min(max, (max + len1 - s2.size()) / 2) + 1, word_size)) - 1;

    auto get_row_num = [&](size_t word) {
        if (word + 1 == words) return len1 - 1;
        return (word + 1) * word_size - 1;
    };

    /* stores the vectors of the current row, so the alignment can be split at this row */
    auto record_bit_row = [&](OSABitRow& out, size_t row) {
        if (first_block == 0)
            out.prev_score = row + 1;
        else {
            /* count backwards to find score at last position in previous block */
            size_t relevant_bits = std::min((first_block + 1) * 64, len1) % 64;
            uint64_t mask = ~UINT64_C(0);
            if (relevant_bits) mask >>= 64 - relevant_bits;

            out.prev_score = scores[first_block] + popcount(vecs[first_block].VN & mask) -
                             popcount(vecs[first_block].VP & mask);
        }

        out.first_block = first_block;
        out.last_block = last_block;
        out.vecs.clear();
        for (size_t word = first_block; word <= last_block; ++word)
            out.vecs.push_back({vecs[word].VP, vecs[word].VN});
    };

    RAPIDFUZZ_IF_CONSTEXPR (RecordBitRow) {
        /* the row before the first row is known without calculating anything: D[i, 0] = i */
        if (stop_row == 0) {
            auto& res_ = getOSABitRowRef(res);
            res_.prev_row.first_block = 0;
            res_.prev_row.last_block = words - 1;
            res_.prev_row.prev_score = 0;
            res_.prev_row.vecs.assign(words, OSAVecs{~UINT64_C(0), 0});
        }
    }

    /* Searching */
    auto iter_s2 = s2.begin();
    for (size_t row = 0; row < s2.size(); ++iter_s2, ++row) {
        uint64_t HP_carry = 1;
        uint64_t HN_carry = 0;

        RAPIDFUZZ_IF_CONSTEXPR (RecordMatrix) {
            auto& res_ = getOSAMatrixRef(res);
            res_.VP.set_offset(row, static_cast<ptrdiff_t>(first_block * word_size));
            res_.VN.set_offset(row, static_cast<ptrdiff_t>(first_block * word_size));
        }

        /* D0 of the previous row and PM of the current row for the previous word. They are required for
         * the transposition crossing a word boundary. */
        uint64_t D0_last = 0;
        uint64_t PM_last = 0;
        if (first_block > 0) {
            D0_last = vecs[first_block - 1].D0;
            PM_last = PM.get(first_block - 1, *iter_s2);
        }

        auto advance_block = [&](size_t word, uint64_t PM_j) {
            Row& cur = vecs[word];
            uint64_t VN = cur.VN;
            uint64_t VP = cur.VP;
            uint64_t D0 = cur.D0;
            uint64_t PM_j_old = cur.PM;

            /* Step 1: Computing D0 */
            uint64_t TR = ((((~D0) & PM_j) << 1) | (((~D0_last) & PM_last) >> 63)) & PM_j_old;
            uint64_t X = PM_j | HN_carry;
            uint64_t D0_new = (((X & VP) + VP) ^ VP) | X | VN | TR;

            /* Step 2: Computing HP and HN */
            uint64_t HP = VN | ~(D0_new | VP);
            uint64_t HN = D0_new & VP;

            uint64_t HP_carry_temp = HP_carry;
            uint64_t HN_carry_temp = HN_carry;
            if (word < words - 1) {
                HP_carry = HP >> 63;
                HN_carry = HN >> 63;
            }
            else {
                HP_carry = bool(HP & Last);
                HN_carry = bool(HN & Last);
            }

            /* Step 3: Computing Vp and VN */
            HP = (HP << 1) | HP_carry_temp;
            HN = (HN << 1) | HN_carry_temp;

            cur.VP = HN | ~(D0_new | HP);
            cur.VN = HP & D0_new;
            cur.D0 = D0_new;
            cur.PM = PM_j;

            RAPIDFUZZ_IF_CONSTEXPR (RecordMatrix) {
                auto& res_ = getOSAMatrixRef(res);
                res_.VP[row][word - first_block] = cur.VP;
                res_.VN[row][word - first_block] = cur.VN;
            }

            D0_last = D0;
            PM_last = PM_j;

            return static_cast<int64_t>(HP_carry) - static_cast<int64_t>(HN_carry);
        };

        /* 1 byte characters fetch the row once, others reload it at the start of each group */
        const uint64_t* PM_row = extended_ascii_only ? PM.get_row(0, *iter_s2) + first_block : nullptr;
        for (size_t word = first_block; word <= last_block; word++) {
            if (!extended_ascii_only &&
                (word == first_block || word % BlockPatternMatchVector::group_size == 0))
                PM_row = PM.get_row(word, *iter_s2);
            scores[word] =
                static_cast<size_t>(static_cast<ptrdiff_t>(scores[word]) + advance_block(word, *PM_row++));
        }

        max = static_cast<size_t>(
            std::min(static_cast<ptrdiff_t>(max),
                     static_cast<ptrdiff_t>(scores[last_block]) +
                         std::max(static_cast<ptrdiff_t>(s2.size()) - static_cast<ptrdiff_t>(row) - 1,
                                  static_cast<ptrdiff_t>(len1) -
                                      (static_cast<ptrdiff_t>((1 + last_block) * word_size - 1) - 1))));

        /*---------- Adjust number of blocks according to Ukkonen ----------*/

        /* Band adjustment: last_block
         * If block is not beneath band, calculate next block. Only next because others are certainly
         * beneath band. */
        if (last_block + 1 < words) {
            ptrdiff_t cond = static_cast<ptrdiff_t>(max + 2 * word_size + row + len1) -
                             static_cast<ptrdiff_t>(scores[last_block] + 2 + s2.size());
            if (static_cast<ptrdiff_t>(get_row_num(last_block)) < cond) {
                last_block++;
                vecs[last_block] = Row();

                size_t chars_in_block = (last_block + 1 == words) ? ((len1 - 1) % word_size + 1) : 64;
                scores[last_block] = scores[last_block - 1] + chars_in_block -
                                     opt_static_cast<size_t>(HP_carry) + opt_static_cast<size_t>(HN_carry);
                scores[last_block] =
                    static_cast<size_t>(static_cast<ptrdiff_t>(scores[last_block]) +
                                        advance_block(last_block, PM.get(last_block, *iter_s2)));
            }
        }

        for (;;) {
            /* in band if score <= k where score >= score_last - word_size + 1 */
            bool in_band_cond1 = scores[last_block] < max + word_size;

            /* in band if row <= max - score - len2 + len1 + i
             * if the condition is met for the first cell in the block, it
             * is met for all other cells in the blocks as well
             */
            ptrdiff_t cond = static_cast<ptrdiff_t>(max + 2 * word_size + row + len1 + 1) -
                             static_cast<ptrdiff_t>(scores[last_block] + 2 + s2.size());
            bool in_band_cond2 = static_cast<ptrdiff_t>(get_row_num(last_block)) <= cond;

            if (in_band_cond1 && in_band_cond2) break;

            /* distance is larger than max, so band stops to exist */
            if (last_block == first_block) {
                res.dist = max + 1;
                return res;
            }
            --last_block;
        }

        /* Band adjustment: first_block */
        for (; first_block < last_block; ++first_block) {
            bool in_band_cond1 = scores[first_block] < max + word_size;

            /* in band if row >= score - max - len2 + len1 + i
             * if this condition is met for the last cell in the block, it
             * is met for all other cells in the blocks as well
             */
            ptrdiff_t cond = static_cast<ptrdiff_t>(scores[first_block] + len1 + row) -
                             static_cast<ptrdiff_t>(max + s2.size());
            bool in_band_cond2 = static_cast<ptrdiff_t>(get_row_num(first_block)) >= cond;

            if (in_band_cond1 && in_band_cond2) break;
        }

        RAPIDFUZZ_IF_CONSTEXPR (RecordBitRow) {
            auto& res_ = getOSABitRowRef(res);
            if (row + 1 == stop_row) record_bit_row(res_.prev_row, row);

            if (row == stop_row) {
                record_bit_row(res_.row, row);
                /* unknown so make sure it is <= max */
                res_.dist = 0;
                return res;
            }
        }
    }

    if (last_block + 1 != words) {
        res.dist = max + 1;
        return res;
    }

    res.dist = scores[words - 1];
    if (res.dist > max) res.dist = max + 1;
    return res;
}

/**
 * @brief recover alignment from bitparallel OSA matrix
 *
 * Only the vertical delta vectors are available. The cell D[i, j] is reached from
 * - D[i - 1, j] (deletion) if VP_j[i] is set
 * - D[i, j - 1] (insertion) if VN_{j-1}[i] is set
 * - D[i - 1, j - 1] (match) if s1[i] == s2[j]
 * - D[i - 2, j - 2] (transposition) if the characters are exchanged. When none of the above applies, the
 *   diagonal does not lead to the score of D[i, j] (it can only be reached by a replacement, which is
 *   more expensive than the transposition), so the transposition is the only remaining option.
 * - D[i - 1, j - 1] (replacement) otherwise
 */
template <typename InputIt1, typename InputIt2>
void osa_recover_alignment(Editops& editops, const Range<InputIt1>& s1, const Range<InputIt2>& s2,
                           const OSAResult<true, false>& matrix, size_t src_pos, size_t dest_pos,
                           size_t editop_pos)
{
    size_t dist = matrix.dist;
    size_t col = s1.size();
    size_t row = s2.size();

    while (row && col) {
        /* Deletion */
        if (matrix.VP.test_bit(row - 1, col - 1)) {
            assert(dist > 0);
            dist--;
            col--;
            editops[editop_pos + dist] = {EditType::Delete, col + src_pos, row + dest_pos};
        }
        /* Insertion */
        else if (row > 1 && matrix.VN.test_bit(row - 2, col - 1)) {
            assert(dist > 0);
            dist--;
            row--;
            editops[editop_pos + dist] = {EditType::Insert, col + src_pos, row + dest_pos};
        }
        /* Match */
        else if (s1[col - 1] == s2[row - 1]) {
            col--;
            row--;
        }
        /* Transposition */
        else if (row > 1 && col > 1 && s1[col - 1] == s2[row - 2] && s1[col - 2] == s2[row - 1]) {
            assert(dist > 0);
            dist--;
            col -= 2;
            row -= 2;
            editops[editop_pos + dist] = {EditType::Transpose, col + src_pos, row + dest_pos,
                                          col + 1 + src_pos, row + 1 + dest_pos};
        }
        /* Replacement */
        else {
            assert(dist > 0);
            dist--;
            col--;
            row--;
            editops[editop_pos + dist] = {EditType::Replace, col + src_pos, row + dest_pos};
        }
    }

    while (col) {
        dist--;
        col--;
        editops[editop_pos + dist] = {EditType::Delete, col + src_pos, row + dest_pos};
    }

    while (row) {
        dist--;
        row--;
        editops[editop_pos + dist] = {EditType::Insert, col + src_pos, row + dest_pos};
    }
}

template <typename InputIt1, typename InputIt2>
void osa_align(Editops& editops, const Range<InputIt1>& s1, const Range<InputIt2>& s2,
               size_t max = std::numeric_limits<size_t>::max(), size_t src_pos = 0, size_t dest_pos = 0,
               size_t editop_pos = 0)
{
    /* upper bound */
    max = std::min(max, std::max(s1.size(), s2.size()));

    OSAResult<true, false> matrix;
    if (s1.empty() || s2.empty())
        matrix.dist = s1.size() + s2.size();
    else if (s1.size() <= 64)
        matrix = osa_hyrroe2003<true>(PatternMatchVector(s1), s1.size(), s2);
    else
        matrix = osa_hyrroe2003_block<true, false>(BlockPatternMatchVector(s1), s1.size(), s2, max);

    assert(matrix.dist <= max);
    if (matrix.dist != 0) {
        if (editops.size() == 0) editops.resize(matrix.dist);

        osa_recover_alignment(editops, s1, s2, matrix, src_pos, dest_pos, editop_pos);
    }
}

/**
 * @brief scores of the cells of a row of the OSA matrix that are part of the Ukkonen band
 */
struct OSAScores {
    size_t first_pos;
    std::vector<size_t> scores;

    /* returns false when the position is outside of the band */
    bool get(size_t pos, size_t& score) const
    {
        if (pos < first_pos || pos - first_pos >= scores.size()) return false;
        score = scores[pos - first_pos];
        return true;
    }
};

static inline OSAScores osa_row_scores(const OSABitRow& row, size_t len1)
{
    OSAScores res;
    res.first_pos = row.first_block * 64;
    size_t last_pos = std::min(len1, (row.last_block + 1) * 64);

    res.scores.resize(last_pos - res.first_pos + 1);
    assume(res.scores.size() != 0);
    assume(res.scores.data() != nullptr);
    res.scores[0] = row.prev_score;
    for (size_t i = res.first_pos; i < last_pos; ++i) {
        const OSAVecs& vecs = row.vecs[i / 64 - row.first_block];
        uint64_t col_mask = UINT64_C(1) << (i % 64);

        size_t score = res.scores[i - res.first_pos];
        score -= bool(vecs.VN & col_mask);
        score += bool(vecs.VP & col_mask);
        res.scores[i - res.first_pos + 1] = score;
    }

    return res;
}

/**
 * @brief position where the alignment is split by Hirschbergs algorithm
 *
 * The alignment is split into
 *   s1[0:left_s1] -> s2[0:left_s2]    (left_score edits)
 *   an optional transposition of s1[left_s1:right_s1] and s2[left_s2:right_s2] (1 edit)
 *   s1[right_s1:] -> s2[right_s2:]    (right_score edits)
 */
struct OSAHirschbergPos {
    size_t left_score;
    size_t right_score;
    size_t left_s1;
    size_t left_s2;
    size_t right_s1;
    size_t right_s2;
    bool transpose;
};

/**
 * @param max initial upper bound for the distance. When the distance is larger, the bound is doubled until
 * it is large enough, so max only affects the runtime and not the result.
 */
template <typename InputIt1, typename InputIt2>
OSAHirschbergPos osa_find_hirschberg_pos(const Range<InputIt1>& s1, const Range<InputIt2>& s2,
                                         size_t max = std::numeric_limits<size_t>::max())
{
    assert(s1.size() > 1);
    assert(s2.size() > 1);

    const size_t len1 = s1.size();
    const size_t left_size = s2.size() / 2;
    const size_t right_size = s2.size() - left_size;

    /* the pattern match vectors do not depend on max, so they are reused when max needs to be increased */
    auto s1_rev = s1.reversed();
    auto s2_rev = s2.reversed();
    BlockPatternMatchVector PM_left(s1);
    BlockPatternMatchVector PM_right(s1_rev);

    /* upper bound of the distance, so there is no need for a larger band */
    const size_t upper_bound = std::max(len1, s2.size());

    while (true) {
        max = std::min(max, upper_bound);

        /* The alignment has to either contain a cell in the row left_size, or a transposition that jumps
         * from the row left_size - 1 to the row left_size + 1. Therefore both of these rows are required
         * for the left and the right side. */
        auto left_row = osa_hyrroe2003_block<false, true>(PM_left, len1, s2, max, left_size - 1);
        if (left_row.dist > max) {
            max = max ? max * 2 : 1;
            continue;
        }

        auto right_row = osa_hyrroe2003_block<false, true>(PM_right, len1, s2_rev, max, right_size - 1);
        if (right_row.dist > max) {
            max = max ? max * 2 : 1;
            continue;
        }

        OSAScores left = osa_row_scores(left_row.row, len1);
        OSAScores left_prev = osa_row_scores(left_row.prev_row, len1);
        OSAScores right = osa_row_scores(right_row.row, len1);
        OSAScores right_prev = osa_row_scores(right_row.prev_row, len1);

        OSAHirschbergPos hpos = {};
        size_t best_score = std::numeric_limits<size_t>::max();

        /* the alignment contains the cell (i, left_size) */
        for (size_t i = 0; i < left.scores.size(); ++i) {
            size_t pos = left.first_pos + i;
            size_t right_score;
            if (!right.get(len1 - pos, right_score)) continue;

            if (left.scores[i] + right_score < best_score) {
                best_score = left.scores[i] + right_score;
                hpos.left_score = left.scores[i];
                hpos.right_score = right_score;
                hpos.left_s1 = hpos.right_s1 = pos;
                hpos.left_s2 = hpos.right_s2 = left_size;
                hpos.transpose = false;
            }
        }

        /* the alignment transposes s1[pos - 2] and s1[pos - 1] with s2[left_size - 1] and s2[left_size] */
        for (size_t pos = 2; pos <= len1; ++pos) {
            if (s1[pos - 2] != s2[left_size] || s1[pos - 1] != s2[left_size - 1] ||
                s1[pos - 2] == s1[pos - 1])
                continue;

            size_t left_score, right_score;
            if (!left_prev.get(pos - 2, left_score) || !right_prev.get(len1 - pos, right_score)) continue;

            if (left_score + 1 + right_score < best_score) {
                best_score = left_score + 1 + right_score;
                hpos.left_score = left_score;
                hpos.right_score = right_score;
                hpos.left_s1 = pos - 2;
                hpos.right_s1 = pos;
                hpos.left_s2 = left_size - 1;
                hpos.right_s2 = left_size + 1;
                hpos.transpose = true;
            }
        }

        if (best_score > max) {
            max = max ? max * 2 : 1;
            continue;
        }

        return hpos;
    }
}

template <typename InputIt1, typename InputIt2>
void osa_align_hirschberg(Editops& editops, Range<InputIt1> s1, Range<InputIt2> s2, size_t src_pos = 0,
                          size_t dest_pos = 0, size_t editop_pos = 0,
                          size_t max = std::numeric_limits<size_t>::max(), bool max_is_guess = false)
{
    /* prefix and suffix are no-ops, which do not need to be added to the editops */
    StringAffix affix = remove_common_affix(s1, s2);
    src_pos += affix.prefix_len;
    dest_pos += affix.prefix_len;

    max = std::min(max, std::max(s1.size(), s2.size()));
    size_t full_band = std::min(s1.size(), 2 * max + 1);

    size_t matrix_size = 2 * full_band * s2.size() / 8;
    if (s1.size() < 65 || s2.size() < 10) {
        /* a band does not help for tiny inputs, so a guess is not required */
        osa_align(editops, s1, s2, std::max(s1.size(), s2.size()), src_pos, dest_pos, editop_pos);
    }
    else if (!max_is_guess && matrix_size < 1024 * 1024) {
        osa_align(editops, s1, s2, max, src_pos, dest_pos, editop_pos);
    }
    /* Hirschbergs algorithm */
    else {
        auto hpos = osa_find_hirschberg_pos(s1, s2, max);
        size_t total = hpos.left_score + hpos.right_score + (hpos.transpose ? 1 : 0);

        if (editops.size() == 0) editops.resize(total);

        osa_align_hirschberg(editops, s1.subseq(0, hpos.left_s1), s2.subseq(0, hpos.left_s2), src_pos,
                             dest_pos, editop_pos, hpos.left_score);

        size_t right_editop_pos = editop_pos + hpos.left_score;
        if (hpos.transpose) {
            editops[right_editop_pos] = {EditType::Transpose, src_pos + hpos.left_s1, dest_pos + hpos.left_s2,
                                         src_pos + hpos.left_s1 + 1, dest_pos + hpos.left_s2 + 1};
            right_editop_pos++;
        }

        osa_align_hirschberg(editops, s1.subseq(hpos.right_s1), s2.subseq(hpos.right_s2),
                             src_pos + hpos.right_s1, dest_pos + hpos.right_s2, right_editop_pos,
                             hpos.right_score);
    }
}

class OSA : public DistanceBase<OSA, size_t, 0, std::numeric_limits<int64_t>::max()> {
    friend DistanceBase<OSA, size_t, 0, std::numeric_limits<int64_t>::max()>;
    friend NormalizedMetricBase<OSA>;

    template <typename InputIt1, typename InputIt2>
    static size_t maximum(const Range<InputIt1>& s1, const Range<InputIt2>& s2)
    {
        return std::max(s1.size(), s2.size());
    }

    template <typename InputIt1, typename InputIt2>
    static size_t _distance(Range<InputIt1> s1, Range<InputIt2> s2, size_t score_cutoff, size_t score_hint)
    {
        if (s2.size() < s1.size()) return _distance(s2, s1, score_cutoff, score_hint);

        remove_common_affix(s1, s2);
        if (s1.empty())
            return (s2.size() <= score_cutoff) ? s2.size() : score_cutoff + 1;
        else if (s1.size() < 64)
            return osa_hyrroe2003<false>(PatternMatchVector(s1), s1.size(), s2, score_cutoff).dist;

        /* upper bound */
        score_cutoff = std::min(score_cutoff, s2.size());
        if (score_cutoff < s2.size() - s1.size()) return score_cutoff + 1;

        if (2 * score_cutoff + 1 <= 64)
            return osa_hyrroe2003_small_band(BlockPatternMatchVector(s1), s1.size(), s2, score_cutoff);
        else
            return osa_hyrroe2003_block<false, false>(BlockPatternMatchVector(s1), s1.size(), s2,
                                                      score_cutoff)
                .dist;
    }
};

template <typename InputIt1, typename InputIt2>
Editops osa_editops(const Range<InputIt1>& s1, const Range<InputIt2>& s2, size_t score_hint)
{
    Editops editops;
    if (score_hint < 31) score_hint = 31;

    size_t max = std::max(s1.size(), s2.size());
    /* A useful score_hint is only used as a guess for the band, which Hirschbergs algorithm grows when it
     * is too small. A hint close to the maximum is ignored, since it saves too little runtime. For short
     * strings recording the full matrix is faster than searching for the band, so the hint is ignored
     * below full_matrix_len. */
    static constexpr size_t full_matrix_len = 768;
    bool max_is_guess = false;
    if (max >= full_matrix_len && score_hint <= (max - 1) / 2) {
        max = score_hint;
        max_is_guess = true;
    }

    osa_align_hirschberg(editops, s1, s2, 0, 0, 0, max, max_is_guess);

    editops.set_src_len(s1.size());
    editops.set_dest_len(s2.size());
    return editops;
}

} // namespace detail
} // namespace rapidfuzz

#include <limits>

namespace rapidfuzz {

/** @defgroup OSA OSA */

/**
 * @brief Overload taking the sequences as iterator ranges `[first1, last1)` and `[first2, last2)`.
 * @ingroup OSA
 */
template <typename InputIt1, typename InputIt2>
size_t osa_distance(InputIt1 first1, InputIt1 last1, InputIt2 first2, InputIt2 last2,
                    size_t score_cutoff = std::numeric_limits<size_t>::max())
{
    return detail::OSA::distance(first1, last1, first2, last2, score_cutoff, score_cutoff);
}

/**
 * @brief Calculates the optimal string alignment (OSA) distance.
 *
 * @ingroup OSA
 * @tparam Sentence1 sequence type with begin() and end()
 * @tparam Sentence2 sequence type with begin() and end()
 * @param s1 first sequence
 * @param s2 second sequence
 * @param score_cutoff Maximum distance that is of interest. If the distance is larger, `score_cutoff + 1` is
 * returned instead. Default is the maximum value, which deactivates this behaviour.
 * @return distance between s1 and s2
 */
template <typename Sentence1, typename Sentence2>
size_t osa_distance(const Sentence1& s1, const Sentence2& s2,
                    size_t score_cutoff = std::numeric_limits<size_t>::max())
{
    return detail::OSA::distance(s1, s2, score_cutoff, score_cutoff);
}

/**
 * @brief Overload taking the sequences as iterator ranges `[first1, last1)` and `[first2, last2)`.
 * @ingroup OSA
 */
template <typename InputIt1, typename InputIt2>
size_t osa_similarity(InputIt1 first1, InputIt1 last1, InputIt2 first2, InputIt2 last2,
                      size_t score_cutoff = 0)
{
    return detail::OSA::similarity(first1, last1, first2, last2, score_cutoff, score_cutoff);
}

/**
 * @brief Calculates the optimal string alignment (OSA) similarity.
 *
 * @ingroup OSA
 * @tparam Sentence1 sequence type with begin() and end()
 * @tparam Sentence2 sequence type with begin() and end()
 * @param s1 first sequence
 * @param s2 second sequence
 * @param score_cutoff Minimum similarity that is of interest. If the similarity is lower, 0 is returned
 * instead. Default is 0, which deactivates this behaviour.
 * @return similarity between s1 and s2
 */
template <typename Sentence1, typename Sentence2>
size_t osa_similarity(const Sentence1& s1, const Sentence2& s2, size_t score_cutoff = 0)
{
    return detail::OSA::similarity(s1, s2, score_cutoff, score_cutoff);
}

/**
 * @brief Overload taking the sequences as iterator ranges `[first1, last1)` and `[first2, last2)`.
 * @ingroup OSA
 */
template <typename InputIt1, typename InputIt2>
double osa_normalized_distance(InputIt1 first1, InputIt1 last1, InputIt2 first2, InputIt2 last2,
                               double score_cutoff = 1.0)
{
    return detail::OSA::normalized_distance(first1, last1, first2, last2, score_cutoff, score_cutoff);
}

/**
 * @brief Calculates the normalized optimal string alignment (OSA) distance as a double between 0.0
 * (identical) and 1.0 (completely different).
 *
 * @ingroup OSA
 * @tparam Sentence1 sequence type with begin() and end()
 * @tparam Sentence2 sequence type with begin() and end()
 * @param s1 first sequence
 * @param s2 second sequence
 * @param score_cutoff Score threshold as a float between 0 and 1.0. For a distance > score_cutoff 1.0 is
 * returned instead. Default is 1.0, which deactivates this behaviour.
 * @return normalized distance between s1 and s2
 */
template <typename Sentence1, typename Sentence2>
double osa_normalized_distance(const Sentence1& s1, const Sentence2& s2, double score_cutoff = 1.0)
{
    return detail::OSA::normalized_distance(s1, s2, score_cutoff, score_cutoff);
}

/**
 * @brief Overload taking the sequences as iterator ranges `[first1, last1)` and `[first2, last2)`.
 * @ingroup OSA
 */
template <typename InputIt1, typename InputIt2>
double osa_normalized_similarity(InputIt1 first1, InputIt1 last1, InputIt2 first2, InputIt2 last2,
                                 double score_cutoff = 0.0)
{
    return detail::OSA::normalized_similarity(first1, last1, first2, last2, score_cutoff, score_cutoff);
}

/**
 * @brief Calculates the normalized optimal string alignment (OSA) similarity as a double between 0.0
 * (completely different) and 1.0 (identical).
 *
 * @ingroup OSA
 * @tparam Sentence1 sequence type with begin() and end()
 * @tparam Sentence2 sequence type with begin() and end()
 * @param s1 first sequence
 * @param s2 second sequence
 * @param score_cutoff Score threshold as a float between 0 and 1.0. For a similarity < score_cutoff 0.0 is
 * returned instead. Default is 0.0, which deactivates this behaviour.
 * @return normalized similarity between s1 and s2
 */
template <typename Sentence1, typename Sentence2>
double osa_normalized_similarity(const Sentence1& s1, const Sentence2& s2, double score_cutoff = 0.0)
{
    return detail::OSA::normalized_similarity(s1, s2, score_cutoff, score_cutoff);
}

/**
 * @brief Overload taking the sequences as iterator ranges `[first1, last1)` and `[first2, last2)`.
 * @ingroup OSA
 */
template <typename InputIt1, typename InputIt2>
Editops osa_editops(InputIt1 first1, InputIt1 last1, InputIt2 first2, InputIt2 last2,
                    size_t score_hint = std::numeric_limits<size_t>::max())
{
    return detail::osa_editops(detail::make_range(first1, last1), detail::make_range(first2, last2),
                               score_hint);
}

/**
 * @brief Calculates the edit operations that turn s1 into s2.
 *
 * @ingroup OSA
 * @tparam Sentence1 sequence type with begin() and end()
 * @tparam Sentence2 sequence type with begin() and end()
 * @param s1 first sequence
 * @param s2 second sequence
 * @param score_hint Expected result. Only used to select a faster implementation, never changes the result.
 * Default deactivates this behaviour.
 * @return edit operations required to turn s1 into s2
 */
template <typename Sentence1, typename Sentence2>
Editops osa_editops(const Sentence1& s1, const Sentence2& s2,
                    size_t score_hint = std::numeric_limits<size_t>::max())
{
    return detail::osa_editops(detail::make_range(s1), detail::make_range(s2), score_hint);
}

#ifdef RAPIDFUZZ_SIMD
namespace experimental {
template <int MaxLen>
struct MultiOSA
    : public detail::MultiDistanceBase<MultiOSA<MaxLen>, size_t, 0, std::numeric_limits<int64_t>::max()> {
private:
    friend detail::MultiDistanceBase<MultiOSA<MaxLen>, size_t, 0, std::numeric_limits<int64_t>::max()>;
    friend detail::MultiNormalizedMetricBase<MultiOSA<MaxLen>, size_t>;

    using VecType = typename std::conditional<
        MaxLen == 8, uint8_t,
        typename std::conditional<MaxLen == 16, uint16_t,
                                  typename std::conditional<MaxLen == 32, uint32_t, uint64_t>::type>::type>::
        type;

public:
    explicit MultiOSA(size_t count) : storage(count)
    {
        str_lens.resize(result_count());
        str_masks.resize(result_count());
    }

    /**
     * @brief get minimum size required for result vectors passed into
     * - distance
     * - similarity
     * - normalized_distance
     * - normalized_similarity
     *
     * @return minimum vector size
     */
    size_t result_count() const
    {
        return storage.result_count();
    }

    template <typename Sentence1>
    void insert(const Sentence1& s1_)
    {
        insert(detail::to_begin(s1_), detail::to_end(s1_));
    }

    template <typename InputIt1>
    void insert(InputIt1 first1, InputIt1 last1)
    {
        size_t len = static_cast<size_t>(std::distance(first1, last1));
        size_t idx = storage.insert(first1, last1);
        str_lens[idx] = static_cast<VecType>(len);
        /* mask used when computing D[m,j] in the paper 10^(m-1). Empty strings are not handled by it */
        str_masks[idx] = len ? static_cast<VecType>(UINT64_C(1) << (len - 1)) : static_cast<VecType>(0);
        this->track_len(len);
    }

private:
    template <typename InputIt2>
    void _distance(size_t* scores, size_t score_count, const detail::Range<InputIt2>& s2,
                   size_t score_cutoff = std::numeric_limits<size_t>::max()) const
    {
        if (score_count < result_count())
            throw std::invalid_argument("scores has to have >= result_count() elements");

        auto scores_ = detail::MutableRange<size_t>(scores, score_count);
        detail::osa_hyrroe2003_simd<VecType>(scores_, storage.PM, str_lens.data(), str_masks.data(), s2,
                                             score_cutoff);
    }

    static size_t length_best_score(size_t len1, size_t len2)
    {
        return (len1 > len2) ? len1 - len2 : len2 - len1;
    }

    static size_t length_maximum(size_t len1, size_t len2)
    {
        return std::max(len1, len2);
    }

    template <typename InputIt2>
    size_t maximum(size_t s1_idx, const detail::Range<InputIt2>& s2) const
    {
        return length_maximum(str_lens[s1_idx], s2.size());
    }

    size_t get_input_count() const noexcept
    {
        return storage.input_count;
    }

    detail::MultiShortPatternStorage<MaxLen> storage;
    std::vector<VecType> str_lens;
    std::vector<VecType> str_masks;
};

struct MultiOSALong
    : public detail::MultiDistanceBase<MultiOSALong, size_t, 0, std::numeric_limits<int64_t>::max()> {
private:
    friend detail::MultiDistanceBase<MultiOSALong, size_t, 0, std::numeric_limits<int64_t>::max()>;
    friend detail::MultiNormalizedMetricBase<MultiOSALong, size_t>;

public:
    MultiOSALong(size_t count, size_t longest_len) : storage(count, longest_len)
    {}

    size_t result_count() const
    {
        return storage.result_count();
    }

    template <typename Sentence1>
    void insert(const Sentence1& s1_)
    {
        insert(detail::to_begin(s1_), detail::to_end(s1_));
    }

    template <typename InputIt1>
    void insert(InputIt1 first1, InputIt1 last1)
    {
        storage.insert(first1, last1);
        str_lens.push_back(static_cast<size_t>(std::distance(first1, last1)));
        this->track_len(str_lens.back());
    }

private:
    template <typename InputIt2>
    void _distance(size_t* scores, size_t score_count, const detail::Range<InputIt2>& s2,
                   size_t score_cutoff = std::numeric_limits<size_t>::max()) const
    {
        storage.for_each_group(scores, score_count,
                               [&](size_t* group_scores, const detail::BlockPatternMatchVector& PM,
                                   size_t word_offset, size_t words, const size_t* lens1) {
                                   detail::osa_simd_blockwise(group_scores, PM, word_offset, words, lens1, s2,
                                                              score_cutoff);
                               });
    }

    static size_t length_best_score(size_t len1, size_t len2)
    {
        return (len1 > len2) ? len1 - len2 : len2 - len1;
    }

    static size_t length_maximum(size_t len1, size_t len2)
    {
        return std::max(len1, len2);
    }

    template <typename InputIt2>
    size_t maximum(size_t s1_idx, const detail::Range<InputIt2>& s2) const
    {
        return length_maximum(str_lens[s1_idx], s2.size());
    }

    size_t get_input_count() const noexcept
    {
        return str_lens.size();
    }

    std::vector<size_t> str_lens;
    detail::MultiLongPatternStorage storage;
};
} /* namespace experimental */
#endif

/**
 * @brief Cached version of the optimal string alignment (OSA) scorer: stores the preprocessed first sequence,
 * so it can be compared with many sequences faster.
 *
 * Calling the member functions does not modify the object, so an instance can be shared between threads.
 *
 * @ingroup OSA
 * @tparam CharT1 character type of the stored sequence
 */
template <typename CharT1>
struct CachedOSA
    : public detail::CachedDistanceBase<CachedOSA<CharT1>, size_t, 0, std::numeric_limits<int64_t>::max()> {
    /**
     * @brief Overload taking the first sequence as iterator range `[first1, last1)`.
     */
    template <typename InputIt1>
    CachedOSA(InputIt1 first1, InputIt1 last1) : s1(first1, last1), PM(detail::make_range(first1, last1))
    {}

    /**
     * @brief Preprocesses the first sequence.
     * @tparam Sentence1 sequence type with begin() and end()
     * @param s1_ sequence that is compared with the sequences passed to the member functions
     */
    template <typename Sentence1>
    explicit CachedOSA(const Sentence1& s1_) : CachedOSA(detail::to_begin(s1_), detail::to_end(s1_))
    {}

private:
    friend detail::CachedDistanceBase<CachedOSA<CharT1>, size_t, 0, std::numeric_limits<int64_t>::max()>;
    friend detail::CachedNormalizedMetricBase<CachedOSA<CharT1>>;

    template <typename InputIt2>
    size_t maximum(const detail::Range<InputIt2>& s2) const
    {
        return std::max(s1.size(), s2.size());
    }

    template <typename InputIt2>
    size_t _distance(const detail::Range<InputIt2>& s2, size_t score_cutoff, size_t) const
    {
        size_t res;
        if (s1.empty())
            res = s2.size();
        else if (s2.empty())
            res = s1.size();
        else if (s1.size() < 64)
            res = detail::osa_hyrroe2003<false>(PM, s1.size(), s2, score_cutoff).dist;
        else
            res = detail::osa_hyrroe2003_block<false, false>(PM, s1.size(), s2, score_cutoff).dist;

        return (res <= score_cutoff) ? res : score_cutoff + 1;
    }

    std::vector<CharT1> s1;
    detail::BlockPatternMatchVector PM;
};

#ifdef RAPIDFUZZ_DEDUCTION_GUIDES
template <typename Sentence1>
CachedOSA(const Sentence1& s1_) -> CachedOSA<char_type<Sentence1>>;

template <typename InputIt1>
CachedOSA(InputIt1 first1, InputIt1 last1) -> CachedOSA<iter_value_t<InputIt1>>;
#endif

} // namespace rapidfuzz

namespace rapidfuzz {
namespace detail {

class Postfix : public SimilarityBase<Postfix, size_t, 0, std::numeric_limits<int64_t>::max()> {
    friend SimilarityBase<Postfix, size_t, 0, std::numeric_limits<int64_t>::max()>;
    friend NormalizedMetricBase<Postfix>;

    template <typename InputIt1, typename InputIt2>
    static size_t maximum(const Range<InputIt1>& s1, const Range<InputIt2>& s2)
    {
        return std::max(s1.size(), s2.size());
    }

    template <typename InputIt1, typename InputIt2>
    static size_t _similarity(Range<InputIt1> s1, Range<InputIt2> s2, size_t score_cutoff, size_t)
    {
        size_t dist = remove_common_suffix(s1, s2);
        return (dist >= score_cutoff) ? dist : 0;
    }
};

} // namespace detail
} // namespace rapidfuzz

#include <limits>

namespace rapidfuzz {

/** @defgroup Postfix Postfix */

/**
 * @brief Overload taking the sequences as iterator ranges `[first1, last1)` and `[first2, last2)`.
 * @ingroup Postfix
 */
template <typename InputIt1, typename InputIt2>
size_t postfix_distance(InputIt1 first1, InputIt1 last1, InputIt2 first2, InputIt2 last2,
                        size_t score_cutoff = std::numeric_limits<size_t>::max())
{
    return detail::Postfix::distance(first1, last1, first2, last2, score_cutoff, score_cutoff);
}

/**
 * @brief Calculates the Postfix distance.
 *
 * @ingroup Postfix
 * @tparam Sentence1 sequence type with begin() and end()
 * @tparam Sentence2 sequence type with begin() and end()
 * @param s1 first sequence
 * @param s2 second sequence
 * @param score_cutoff Maximum distance that is of interest. If the distance is larger, `score_cutoff + 1` is
 * returned instead. Default is the maximum value, which deactivates this behaviour.
 * @return distance between s1 and s2
 */
template <typename Sentence1, typename Sentence2>
size_t postfix_distance(const Sentence1& s1, const Sentence2& s2,
                        size_t score_cutoff = std::numeric_limits<size_t>::max())
{
    return detail::Postfix::distance(s1, s2, score_cutoff, score_cutoff);
}

/**
 * @brief Overload taking the sequences as iterator ranges `[first1, last1)` and `[first2, last2)`.
 * @ingroup Postfix
 */
template <typename InputIt1, typename InputIt2>
size_t postfix_similarity(InputIt1 first1, InputIt1 last1, InputIt2 first2, InputIt2 last2,
                          size_t score_cutoff = 0)
{
    return detail::Postfix::similarity(first1, last1, first2, last2, score_cutoff, score_cutoff);
}

/**
 * @brief Calculates the Postfix similarity.
 *
 * @ingroup Postfix
 * @tparam Sentence1 sequence type with begin() and end()
 * @tparam Sentence2 sequence type with begin() and end()
 * @param s1 first sequence
 * @param s2 second sequence
 * @param score_cutoff Minimum similarity that is of interest. If the similarity is lower, 0 is returned
 * instead. Default is 0, which deactivates this behaviour.
 * @return similarity between s1 and s2
 */
template <typename Sentence1, typename Sentence2>
size_t postfix_similarity(const Sentence1& s1, const Sentence2& s2, size_t score_cutoff = 0)
{
    return detail::Postfix::similarity(s1, s2, score_cutoff, score_cutoff);
}

/**
 * @brief Overload taking the sequences as iterator ranges `[first1, last1)` and `[first2, last2)`.
 * @ingroup Postfix
 */
template <typename InputIt1, typename InputIt2>
double postfix_normalized_distance(InputIt1 first1, InputIt1 last1, InputIt2 first2, InputIt2 last2,
                                   double score_cutoff = 1.0)
{
    return detail::Postfix::normalized_distance(first1, last1, first2, last2, score_cutoff, score_cutoff);
}

/**
 * @brief Calculates the normalized Postfix distance as a double between 0.0 (identical) and 1.0 (completely
 * different).
 *
 * @ingroup Postfix
 * @tparam Sentence1 sequence type with begin() and end()
 * @tparam Sentence2 sequence type with begin() and end()
 * @param s1 first sequence
 * @param s2 second sequence
 * @param score_cutoff Score threshold as a float between 0 and 1.0. For a distance > score_cutoff 1.0 is
 * returned instead. Default is 1.0, which deactivates this behaviour.
 * @return normalized distance between s1 and s2
 */
template <typename Sentence1, typename Sentence2>
double postfix_normalized_distance(const Sentence1& s1, const Sentence2& s2, double score_cutoff = 1.0)
{
    return detail::Postfix::normalized_distance(s1, s2, score_cutoff, score_cutoff);
}

/**
 * @brief Overload taking the sequences as iterator ranges `[first1, last1)` and `[first2, last2)`.
 * @ingroup Postfix
 */
template <typename InputIt1, typename InputIt2>
double postfix_normalized_similarity(InputIt1 first1, InputIt1 last1, InputIt2 first2, InputIt2 last2,
                                     double score_cutoff = 0.0)
{
    return detail::Postfix::normalized_similarity(first1, last1, first2, last2, score_cutoff, score_cutoff);
}

/**
 * @brief Calculates the normalized Postfix similarity as a double between 0.0 (completely different) and 1.0
 * (identical).
 *
 * @ingroup Postfix
 * @tparam Sentence1 sequence type with begin() and end()
 * @tparam Sentence2 sequence type with begin() and end()
 * @param s1 first sequence
 * @param s2 second sequence
 * @param score_cutoff Score threshold as a float between 0 and 1.0. For a similarity < score_cutoff 0.0 is
 * returned instead. Default is 0.0, which deactivates this behaviour.
 * @return normalized similarity between s1 and s2
 */
template <typename Sentence1, typename Sentence2>
double postfix_normalized_similarity(const Sentence1& s1, const Sentence2& s2, double score_cutoff = 0.0)
{
    return detail::Postfix::normalized_similarity(s1, s2, score_cutoff, score_cutoff);
}

/**
 * @brief Cached version of the Postfix scorer: stores the preprocessed first sequence, so it can be compared
 * with many sequences faster.
 *
 * Calling the member functions does not modify the object, so an instance can be shared between threads.
 *
 * @ingroup Postfix
 * @tparam CharT1 character type of the stored sequence
 */
template <typename CharT1>
struct CachedPostfix : public detail::CachedSimilarityBase<CachedPostfix<CharT1>, size_t, 0,
                                                           std::numeric_limits<int64_t>::max()> {
    /**
     * @brief Overload taking the first sequence as iterator range `[first1, last1)`.
     */
    template <typename InputIt1>
    CachedPostfix(InputIt1 first1, InputIt1 last1) : s1(first1, last1)
    {}

    /**
     * @brief Preprocesses the first sequence.
     * @tparam Sentence1 sequence type with begin() and end()
     * @param s1_ sequence that is compared with the sequences passed to the member functions
     */
    template <typename Sentence1>
    explicit CachedPostfix(const Sentence1& s1_) : CachedPostfix(detail::to_begin(s1_), detail::to_end(s1_))
    {}

private:
    friend detail::CachedSimilarityBase<CachedPostfix<CharT1>, size_t, 0,
                                        std::numeric_limits<int64_t>::max()>;
    friend detail::CachedNormalizedMetricBase<CachedPostfix<CharT1>>;

    template <typename InputIt2>
    size_t maximum(const detail::Range<InputIt2>& s2) const
    {
        return std::max(s1.size(), s2.size());
    }

    template <typename InputIt2>
    size_t _similarity(detail::Range<InputIt2> s2, size_t score_cutoff, size_t score_hint) const
    {
        return detail::Postfix::similarity(s1, s2, score_cutoff, score_hint);
    }

    std::vector<CharT1> s1;
};

#ifdef RAPIDFUZZ_DEDUCTION_GUIDES
template <typename Sentence1>
explicit CachedPostfix(const Sentence1& s1_) -> CachedPostfix<char_type<Sentence1>>;

template <typename InputIt1>
CachedPostfix(InputIt1 first1, InputIt1 last1) -> CachedPostfix<iter_value_t<InputIt1>>;
#endif

} // namespace rapidfuzz

namespace rapidfuzz {
namespace detail {

class Prefix : public SimilarityBase<Prefix, size_t, 0, std::numeric_limits<int64_t>::max()> {
    friend SimilarityBase<Prefix, size_t, 0, std::numeric_limits<int64_t>::max()>;
    friend NormalizedMetricBase<Prefix>;

    template <typename InputIt1, typename InputIt2>
    static size_t maximum(const Range<InputIt1>& s1, const Range<InputIt2>& s2)
    {
        return std::max(s1.size(), s2.size());
    }

    template <typename InputIt1, typename InputIt2>
    static size_t _similarity(Range<InputIt1> s1, Range<InputIt2> s2, size_t score_cutoff, size_t)
    {
        size_t dist = remove_common_prefix(s1, s2);
        return (dist >= score_cutoff) ? dist : 0;
    }
};

} // namespace detail
} // namespace rapidfuzz

#include <limits>

namespace rapidfuzz {

/** @defgroup Prefix Prefix */

/**
 * @brief Overload taking the sequences as iterator ranges `[first1, last1)` and `[first2, last2)`.
 * @ingroup Prefix
 */
template <typename InputIt1, typename InputIt2>
size_t prefix_distance(InputIt1 first1, InputIt1 last1, InputIt2 first2, InputIt2 last2,
                       size_t score_cutoff = std::numeric_limits<size_t>::max())
{
    return detail::Prefix::distance(first1, last1, first2, last2, score_cutoff, score_cutoff);
}

/**
 * @brief Calculates the Prefix distance.
 *
 * @ingroup Prefix
 * @tparam Sentence1 sequence type with begin() and end()
 * @tparam Sentence2 sequence type with begin() and end()
 * @param s1 first sequence
 * @param s2 second sequence
 * @param score_cutoff Maximum distance that is of interest. If the distance is larger, `score_cutoff + 1` is
 * returned instead. Default is the maximum value, which deactivates this behaviour.
 * @return distance between s1 and s2
 */
template <typename Sentence1, typename Sentence2>
size_t prefix_distance(const Sentence1& s1, const Sentence2& s2,
                       size_t score_cutoff = std::numeric_limits<size_t>::max())
{
    return detail::Prefix::distance(s1, s2, score_cutoff, score_cutoff);
}

/**
 * @brief Overload taking the sequences as iterator ranges `[first1, last1)` and `[first2, last2)`.
 * @ingroup Prefix
 */
template <typename InputIt1, typename InputIt2>
size_t prefix_similarity(InputIt1 first1, InputIt1 last1, InputIt2 first2, InputIt2 last2,
                         size_t score_cutoff = 0)
{
    return detail::Prefix::similarity(first1, last1, first2, last2, score_cutoff, score_cutoff);
}

/**
 * @brief Calculates the Prefix similarity.
 *
 * @ingroup Prefix
 * @tparam Sentence1 sequence type with begin() and end()
 * @tparam Sentence2 sequence type with begin() and end()
 * @param s1 first sequence
 * @param s2 second sequence
 * @param score_cutoff Minimum similarity that is of interest. If the similarity is lower, 0 is returned
 * instead. Default is 0, which deactivates this behaviour.
 * @return similarity between s1 and s2
 */
template <typename Sentence1, typename Sentence2>
size_t prefix_similarity(const Sentence1& s1, const Sentence2& s2, size_t score_cutoff = 0)
{
    return detail::Prefix::similarity(s1, s2, score_cutoff, score_cutoff);
}

/**
 * @brief Overload taking the sequences as iterator ranges `[first1, last1)` and `[first2, last2)`.
 * @ingroup Prefix
 */
template <typename InputIt1, typename InputIt2>
double prefix_normalized_distance(InputIt1 first1, InputIt1 last1, InputIt2 first2, InputIt2 last2,
                                  double score_cutoff = 1.0)
{
    return detail::Prefix::normalized_distance(first1, last1, first2, last2, score_cutoff, score_cutoff);
}

/**
 * @brief Calculates the normalized Prefix distance as a double between 0.0 (identical) and 1.0 (completely
 * different).
 *
 * @ingroup Prefix
 * @tparam Sentence1 sequence type with begin() and end()
 * @tparam Sentence2 sequence type with begin() and end()
 * @param s1 first sequence
 * @param s2 second sequence
 * @param score_cutoff Score threshold as a float between 0 and 1.0. For a distance > score_cutoff 1.0 is
 * returned instead. Default is 1.0, which deactivates this behaviour.
 * @return normalized distance between s1 and s2
 */
template <typename Sentence1, typename Sentence2>
double prefix_normalized_distance(const Sentence1& s1, const Sentence2& s2, double score_cutoff = 1.0)
{
    return detail::Prefix::normalized_distance(s1, s2, score_cutoff, score_cutoff);
}

/**
 * @brief Overload taking the sequences as iterator ranges `[first1, last1)` and `[first2, last2)`.
 * @ingroup Prefix
 */
template <typename InputIt1, typename InputIt2>
double prefix_normalized_similarity(InputIt1 first1, InputIt1 last1, InputIt2 first2, InputIt2 last2,
                                    double score_cutoff = 0.0)
{
    return detail::Prefix::normalized_similarity(first1, last1, first2, last2, score_cutoff, score_cutoff);
}

/**
 * @brief Calculates the normalized Prefix similarity as a double between 0.0 (completely different) and 1.0
 * (identical).
 *
 * @ingroup Prefix
 * @tparam Sentence1 sequence type with begin() and end()
 * @tparam Sentence2 sequence type with begin() and end()
 * @param s1 first sequence
 * @param s2 second sequence
 * @param score_cutoff Score threshold as a float between 0 and 1.0. For a similarity < score_cutoff 0.0 is
 * returned instead. Default is 0.0, which deactivates this behaviour.
 * @return normalized similarity between s1 and s2
 */
template <typename Sentence1, typename Sentence2>
double prefix_normalized_similarity(const Sentence1& s1, const Sentence2& s2, double score_cutoff = 0.0)
{
    return detail::Prefix::normalized_similarity(s1, s2, score_cutoff, score_cutoff);
}

/**
 * @brief Cached version of the Prefix scorer: stores the preprocessed first sequence, so it can be compared
 * with many sequences faster.
 *
 * Calling the member functions does not modify the object, so an instance can be shared between threads.
 *
 * @ingroup Prefix
 * @tparam CharT1 character type of the stored sequence
 */
template <typename CharT1>
struct CachedPrefix : public detail::CachedSimilarityBase<CachedPrefix<CharT1>, size_t, 0,
                                                          std::numeric_limits<int64_t>::max()> {
    /**
     * @brief Overload taking the first sequence as iterator range `[first1, last1)`.
     */
    template <typename InputIt1>
    CachedPrefix(InputIt1 first1, InputIt1 last1) : s1(first1, last1)
    {}

    /**
     * @brief Preprocesses the first sequence.
     * @tparam Sentence1 sequence type with begin() and end()
     * @param s1_ sequence that is compared with the sequences passed to the member functions
     */
    template <typename Sentence1>
    explicit CachedPrefix(const Sentence1& s1_) : CachedPrefix(detail::to_begin(s1_), detail::to_end(s1_))
    {}

private:
    friend detail::CachedSimilarityBase<CachedPrefix<CharT1>, size_t, 0, std::numeric_limits<int64_t>::max()>;
    friend detail::CachedNormalizedMetricBase<CachedPrefix<CharT1>>;

    template <typename InputIt2>
    size_t maximum(const detail::Range<InputIt2>& s2) const
    {
        return std::max(s1.size(), s2.size());
    }

    template <typename InputIt2>
    size_t _similarity(detail::Range<InputIt2> s2, size_t score_cutoff, size_t) const
    {
        return detail::Prefix::similarity(s1, s2, score_cutoff, score_cutoff);
    }

    std::vector<CharT1> s1;
};

#ifdef RAPIDFUZZ_DEDUCTION_GUIDES
template <typename Sentence1>
explicit CachedPrefix(const Sentence1& s1_) -> CachedPrefix<char_type<Sentence1>>;

template <typename InputIt1>
CachedPrefix(InputIt1 first1, InputIt1 last1) -> CachedPrefix<iter_value_t<InputIt1>>;
#endif

} // namespace rapidfuzz

#include <algorithm>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <vector>

namespace rapidfuzz {
namespace detail {

static inline void smith_waterman_check_weights(SmithWatermanWeightTable weights)
{
    if (weights.match <= 0 || weights.mismatch > 0 || weights.gap > 0)
        throw std::invalid_argument("match has to be positive, while mismatch and gap can't be");
}

/**
 * @brief score of an alignment that matches all of the shorter sequence
 *
 * When only one of the sequences is empty this is 0 as when both are, so the normalized distance handles that
 * case on its own.
 *
 * Every function calculates this before anything else, so this is where the weights are checked.
 */
static inline size_t smith_waterman_maximum(size_t len1, size_t len2, SmithWatermanWeightTable weights)
{
    smith_waterman_check_weights(weights);
    return std::min(len1, len2) * static_cast<size_t>(weights.match);
}

static inline bool smith_waterman_can_reach_target(size_t rows_left, size_t len1, size_t match,
                                                   size_t row_best, size_t best, size_t score_cutoff)
{
    size_t target = std::max(score_cutoff, best + 1);
    /* Cap the product at the same bound as the maximum possible score. */
    return std::min(rows_left, len1) * match >= target - row_best;
}

/**
 * @brief score of the best local alignment with linear gap costs
 *
 * The algorithm is described by @cite smith_waterman_1981. Only the last row of the matrix is stored,
 * so this requires O(N) memory and O(N*M) time.
 */
template <typename InputIt1, typename InputIt2>
size_t smith_waterman_similarity(const Range<InputIt1>& s1, const Range<InputIt2>& s2,
                                 SmithWatermanWeightTable weights, size_t score_cutoff)
{
    size_t maximum = smith_waterman_maximum(s1.size(), s2.size(), weights);
    if (maximum == 0 || score_cutoff > maximum) return 0;

    /* best score of an alignment that ends at the current character of s2 and each character of s1 */
    std::vector<int64_t> cache(s1.size());
    int64_t best = 0;
    size_t rows_left = s2.size();

    for (const auto& ch2 : s2) {
        auto cache_iter = cache.begin();
        int64_t diag = 0;
        int64_t left = 0;
        int64_t row_best = 0;

        for (const auto& ch1 : s1) {
            int64_t up = *cache_iter;
            int64_t score = diag + ((ch1 == ch2) ? weights.match : weights.mismatch);
            score = std::max(score, up + weights.gap);
            score = std::max<int64_t>(score, 0);
            /* only this depends on the previous cell. Having it last keeps the dependency chain short */
            score = std::max(score, left + weights.gap);

            row_best = std::max(row_best, score);
            *cache_iter = score;
            ++cache_iter;
            diag = up;
            left = score;
        }

        best = std::max(best, row_best);
        --rows_left;
        if (static_cast<size_t>(best) == maximum) return maximum;
        if (!smith_waterman_can_reach_target(rows_left, s1.size(), static_cast<size_t>(weights.match),
                                             static_cast<size_t>(row_best), static_cast<size_t>(best),
                                             score_cutoff))
        {
            break;
        }
    }

    size_t sim = static_cast<size_t>(best);
    return (sim >= score_cutoff) ? sim : 0;
}

/**
 * @brief best local alignment including its position in both sequences
 *
 * This stores for each position where the alignment that ends there started, so it still only requires
 * O(N) memory. When multiple alignments have the best score, the one that ends first in s2 and then in s1
 * is returned. It starts where a traceback from this end to the first cell with a score of 0 would stop,
 * when that prefers aligning two characters over skipping one of s1 over skipping one of s2.
 */
template <typename InputIt1, typename InputIt2>
ScoreAlignment<size_t> smith_waterman_alignment(const Range<InputIt1>& s1, const Range<InputIt2>& s2,
                                                SmithWatermanWeightTable weights, size_t score_cutoff)
{
    struct Cell {
        int64_t score;
        size_t s1_start;
        size_t s2_start;
    };

    ScoreAlignment<size_t> res;
    size_t maximum = smith_waterman_maximum(s1.size(), s2.size(), weights);
    if (maximum == 0 || score_cutoff > maximum) return res;

    std::vector<Cell> cache(s1.size() + 1, Cell{0, 0, 0});

    size_t s2_pos = 0;
    for (const auto& ch2 : s2) {
        auto cache_iter = cache.begin();
        Cell diag = *cache_iter;
        int64_t row_best = 0;

        size_t s1_pos = 0;
        for (const auto& ch1 : s1) {
            /* an alignment with a score of 0 is empty, so a new one starts here */
            Cell cell = (diag.score > 0) ? diag : Cell{0, s1_pos, s2_pos};
            cell.score += (ch1 == ch2) ? weights.match : weights.mismatch;

            /* skip the character of s1 */
            if (cache_iter->score + weights.gap > cell.score) {
                cell = *cache_iter;
                cell.score += weights.gap;
            }
            /* skip the character of s2 */
            if ((cache_iter + 1)->score + weights.gap > cell.score) {
                cell = *(cache_iter + 1);
                cell.score += weights.gap;
            }
            if (cell.score < 0) cell.score = 0;

            ++cache_iter;
            ++s1_pos;
            diag = *cache_iter;
            *cache_iter = cell;
            row_best = std::max(row_best, cell.score);

            if (static_cast<size_t>(cell.score) > res.score) {
                res = ScoreAlignment<size_t>(static_cast<size_t>(cell.score), cell.s1_start, s1_pos,
                                             cell.s2_start, s2_pos + 1);
                if (res.score == maximum) return res;
            }
        }
        ++s2_pos;
        if (!smith_waterman_can_reach_target(s2.size() - s2_pos, s1.size(),
                                             static_cast<size_t>(weights.match),
                                             static_cast<size_t>(row_best), res.score, score_cutoff))
        {
            break;
        }
    }

    return (res.score >= score_cutoff) ? res : ScoreAlignment<size_t>();
}

class SmithWaterman : public SimilarityBase<SmithWaterman, size_t, 0, std::numeric_limits<int64_t>::max(),
                                            SmithWatermanWeightTable> {
    friend SimilarityBase<SmithWaterman, size_t, 0, std::numeric_limits<int64_t>::max(),
                          SmithWatermanWeightTable>;
    friend NormalizedMetricBase<SmithWaterman, SmithWatermanWeightTable>;

    template <typename InputIt1, typename InputIt2>
    static size_t maximum(const Range<InputIt1>& s1, const Range<InputIt2>& s2,
                          SmithWatermanWeightTable weights)
    {
        return smith_waterman_maximum(s1.size(), s2.size(), weights);
    }

    template <typename InputIt1, typename InputIt2>
    static size_t _similarity(const Range<InputIt1>& s1, const Range<InputIt2>& s2,
                              SmithWatermanWeightTable weights, size_t score_cutoff, size_t)
    {
        return smith_waterman_similarity(s1, s2, weights, score_cutoff);
    }

    /* NormalizedMetricBase returns 0.0 for a maximum of 0, which is only right when both sequences are empty.
     * When just one of them is, they are completely different */
    template <typename InputIt1, typename InputIt2>
    static double _normalized_distance(const Range<InputIt1>& s1, const Range<InputIt2>& s2,
                                       SmithWatermanWeightTable weights, double score_cutoff,
                                       double score_hint)
    {
        if (smith_waterman_maximum(s1.size(), s2.size(), weights) == 0 && s1.empty() != s2.empty())
            return 1.0;

        return NormalizedMetricBase<SmithWaterman, SmithWatermanWeightTable>::_normalized_distance(
            s1, s2, weights, score_cutoff, score_hint);
    }
};

} // namespace detail
} // namespace rapidfuzz

#include <limits>
#include <vector>

namespace rapidfuzz {

/** @defgroup SmithWaterman SmithWaterman */

/**
 * @brief Overload taking the sequences as iterator ranges `[first1, last1)` and `[first2, last2)`.
 * @ingroup SmithWaterman
 */
template <typename InputIt1, typename InputIt2>
size_t smith_waterman_distance(InputIt1 first1, InputIt1 last1, InputIt2 first2, InputIt2 last2,
                               SmithWatermanWeightTable weights = {1, -1, -1},
                               size_t score_cutoff = std::numeric_limits<size_t>::max())
{
    return detail::SmithWaterman::distance(first1, last1, first2, last2, weights, score_cutoff, score_cutoff);
}

/**
 * @brief Calculates the Smith-Waterman distance.
 *
 * @ingroup SmithWaterman
 * @tparam Sentence1 sequence type with begin() and end()
 * @tparam Sentence2 sequence type with begin() and end()
 * @param s1 first sequence
 * @param s2 second sequence
 * @param weights Scores in the form `{match, mismatch, gap}`. match has to be positive, mismatch and gap
 * can't be, otherwise `std::invalid_argument` is thrown. Default is {1, -1, -1}.
 * @param score_cutoff Maximum distance that is of interest. If the distance is larger, `score_cutoff + 1` is
 * returned instead. Default is the maximum value, which deactivates this behaviour.
 * @return distance between s1 and s2
 */
template <typename Sentence1, typename Sentence2>
size_t smith_waterman_distance(const Sentence1& s1, const Sentence2& s2,
                               SmithWatermanWeightTable weights = {1, -1, -1},
                               size_t score_cutoff = std::numeric_limits<size_t>::max())
{
    return detail::SmithWaterman::distance(s1, s2, weights, score_cutoff, score_cutoff);
}

/**
 * @brief Overload taking the sequences as iterator ranges `[first1, last1)` and `[first2, last2)`.
 * @ingroup SmithWaterman
 */
template <typename InputIt1, typename InputIt2>
size_t smith_waterman_similarity(InputIt1 first1, InputIt1 last1, InputIt2 first2, InputIt2 last2,
                                 SmithWatermanWeightTable weights = {1, -1, -1}, size_t score_cutoff = 0)
{
    return detail::SmithWaterman::similarity(first1, last1, first2, last2, weights, score_cutoff,
                                             score_cutoff);
}

/**
 * @brief Calculates the Smith-Waterman similarity.
 *
 * @ingroup SmithWaterman
 * @tparam Sentence1 sequence type with begin() and end()
 * @tparam Sentence2 sequence type with begin() and end()
 * @param s1 first sequence
 * @param s2 second sequence
 * @param weights Scores in the form `{match, mismatch, gap}`. match has to be positive, mismatch and gap
 * can't be, otherwise `std::invalid_argument` is thrown. Default is {1, -1, -1}.
 * @param score_cutoff Minimum similarity that is of interest. If the similarity is lower, 0 is returned
 * instead. Default is 0, which deactivates this behaviour.
 * @return similarity between s1 and s2
 */
template <typename Sentence1, typename Sentence2>
size_t smith_waterman_similarity(const Sentence1& s1, const Sentence2& s2,
                                 SmithWatermanWeightTable weights = {1, -1, -1}, size_t score_cutoff = 0)
{
    return detail::SmithWaterman::similarity(s1, s2, weights, score_cutoff, score_cutoff);
}

/**
 * @brief Overload taking the sequences as iterator ranges `[first1, last1)` and `[first2, last2)`.
 * @ingroup SmithWaterman
 */
template <typename InputIt1, typename InputIt2>
double smith_waterman_normalized_distance(InputIt1 first1, InputIt1 last1, InputIt2 first2, InputIt2 last2,
                                          SmithWatermanWeightTable weights = {1, -1, -1},
                                          double score_cutoff = 1.0)
{
    return detail::SmithWaterman::normalized_distance(first1, last1, first2, last2, weights, score_cutoff,
                                                      score_cutoff);
}

/**
 * @brief Calculates the normalized Smith-Waterman distance as a double between 0.0 (identical) and 1.0
 * (completely different).
 *
 * @ingroup SmithWaterman
 * @tparam Sentence1 sequence type with begin() and end()
 * @tparam Sentence2 sequence type with begin() and end()
 * @param s1 first sequence
 * @param s2 second sequence
 * @param weights Scores in the form `{match, mismatch, gap}`. match has to be positive, mismatch and gap
 * can't be, otherwise `std::invalid_argument` is thrown. Default is {1, -1, -1}.
 * @param score_cutoff Score threshold as a float between 0 and 1.0. For a distance > score_cutoff 1.0 is
 * returned instead. Default is 1.0, which deactivates this behaviour.
 * @return normalized distance between s1 and s2
 */
template <typename Sentence1, typename Sentence2>
double smith_waterman_normalized_distance(const Sentence1& s1, const Sentence2& s2,
                                          SmithWatermanWeightTable weights = {1, -1, -1},
                                          double score_cutoff = 1.0)
{
    return detail::SmithWaterman::normalized_distance(s1, s2, weights, score_cutoff, score_cutoff);
}

/**
 * @brief Overload taking the sequences as iterator ranges `[first1, last1)` and `[first2, last2)`.
 * @ingroup SmithWaterman
 */
template <typename InputIt1, typename InputIt2>
double smith_waterman_normalized_similarity(InputIt1 first1, InputIt1 last1, InputIt2 first2, InputIt2 last2,
                                            SmithWatermanWeightTable weights = {1, -1, -1},
                                            double score_cutoff = 0.0)
{
    return detail::SmithWaterman::normalized_similarity(first1, last1, first2, last2, weights, score_cutoff,
                                                        score_cutoff);
}

/**
 * @brief Calculates the normalized Smith-Waterman similarity as a double between 0.0 (completely different)
 * and 1.0 (identical).
 *
 * @ingroup SmithWaterman
 * @tparam Sentence1 sequence type with begin() and end()
 * @tparam Sentence2 sequence type with begin() and end()
 * @param s1 first sequence
 * @param s2 second sequence
 * @param weights Scores in the form `{match, mismatch, gap}`. match has to be positive, mismatch and gap
 * can't be, otherwise `std::invalid_argument` is thrown. Default is {1, -1, -1}.
 * @param score_cutoff Score threshold as a float between 0 and 1.0. For a similarity < score_cutoff 0.0 is
 * returned instead. Default is 0.0, which deactivates this behaviour.
 * @return normalized similarity between s1 and s2
 */
template <typename Sentence1, typename Sentence2>
double smith_waterman_normalized_similarity(const Sentence1& s1, const Sentence2& s2,
                                            SmithWatermanWeightTable weights = {1, -1, -1},
                                            double score_cutoff = 0.0)
{
    return detail::SmithWaterman::normalized_similarity(s1, s2, weights, score_cutoff, score_cutoff);
}

/**
 * @brief Calculates the best local alignment of two sequences as its score and the part of
 * each sequence that it covers
 *
 * @details
 * The score is the similarity. When no characters match, it is 0 and both parts are empty.
 *
 * When multiple alignments have the best score, the one that ends first in the second sequence
 * and then in the first sequence is returned. It starts where a traceback from this end to the
 * first cell with a score of 0 would stop, when that prefers aligning two characters over
 * skipping one of the first sequence over skipping one of the second sequence. This depends on
 * the order of the sequences, so swapping them does not always swap the two parts of the result.
 *
 * @tparam InputIt1 iterator of the first sequence
 * @tparam InputIt2 iterator of the second sequence
 *
 * @param first1 start of the first sequence
 * @param last1 end of the first sequence
 * @param first2 start of the second sequence
 * @param last2 end of the second sequence
 * @param weights
 *   The scores in the form (match, mismatch, gap). Default is {1, -1, -1}.
 *   match has to be positive, while mismatch and gap can't be.
 *   Otherwise std::invalid_argument is thrown.
 * @param score_cutoff
 *   Optional argument for a score threshold. For a score < score_cutoff
 *   an empty alignment with a score of 0 is returned instead. Default is 0,
 *   which deactivates this behaviour.
 *
 * @return the score, the part of the first sequence as src_start and src_end
 *   and the part of the second sequence as dest_start and dest_end
 */
/**
 * @brief Overload taking the sequences as iterator ranges `[first1, last1)` and `[first2, last2)`.
 * @ingroup SmithWaterman
 */
template <typename InputIt1, typename InputIt2>
ScoreAlignment<size_t>
smith_waterman_alignment(InputIt1 first1, InputIt1 last1, InputIt2 first2, InputIt2 last2,
                         SmithWatermanWeightTable weights = {1, -1, -1}, size_t score_cutoff = 0)
{
    return detail::smith_waterman_alignment(detail::make_range(first1, last1),
                                            detail::make_range(first2, last2), weights, score_cutoff);
}

/**
 * @brief Calculates the best local alignment as its score and the part of each sequence that it covers.
 *
 * @ingroup SmithWaterman
 * @tparam Sentence1 sequence type with begin() and end()
 * @tparam Sentence2 sequence type with begin() and end()
 * @param s1 first sequence
 * @param s2 second sequence
 * @param weights Scores in the form `{match, mismatch, gap}`. match has to be positive, mismatch and gap
 * can't be, otherwise `std::invalid_argument` is thrown. Default is {1, -1, -1}.
 * @param score_cutoff Minimum similarity that is of interest. If the similarity is lower, 0 is returned
 * instead. Default is 0, which deactivates this behaviour.
 * @return the score and the aligned parts as src_start/src_end and dest_start/dest_end
 */
template <typename Sentence1, typename Sentence2>
ScoreAlignment<size_t> smith_waterman_alignment(const Sentence1& s1, const Sentence2& s2,
                                                SmithWatermanWeightTable weights = {1, -1, -1},
                                                size_t score_cutoff = 0)
{
    return detail::smith_waterman_alignment(detail::make_range(s1), detail::make_range(s2), weights,
                                            score_cutoff);
}

/**
 * @brief Cached version of the Smith-Waterman scorer: stores the preprocessed first sequence, so it can be
 * compared with many sequences faster.
 *
 * Calling the member functions does not modify the object, so an instance can be shared between threads.
 *
 * @ingroup SmithWaterman
 * @tparam CharT1 character type of the stored sequence
 */
template <typename CharT1>
struct CachedSmithWaterman : public detail::CachedSimilarityBase<CachedSmithWaterman<CharT1>, size_t, 0,
                                                                 std::numeric_limits<int64_t>::max()> {

    /**
     * @brief Overload taking the first sequence as iterator range `[first1, last1)`.
     */
    template <typename InputIt1>
    CachedSmithWaterman(InputIt1 first1, InputIt1 last1, SmithWatermanWeightTable aWeights = {1, -1, -1})
        : s1(first1, last1), weights(aWeights)
    {
        detail::smith_waterman_check_weights(weights);
    }

    /**
     * @brief Preprocesses the first sequence.
     * @tparam Sentence1 sequence type with begin() and end()
     * @param s1_ sequence that is compared with the sequences passed to the member functions
     * @param aWeights Scores in the form `{match, mismatch, gap}`. match has to be positive, mismatch and gap
     * can't be. Default is {1, -1, -1}.
     */
    template <typename Sentence1>
    explicit CachedSmithWaterman(const Sentence1& s1_, SmithWatermanWeightTable aWeights = {1, -1, -1})
        : CachedSmithWaterman(detail::to_begin(s1_), detail::to_end(s1_), aWeights)
    {}

private:
    friend detail::CachedSimilarityBase<CachedSmithWaterman<CharT1>, size_t, 0,
                                        std::numeric_limits<int64_t>::max()>;
    friend detail::CachedNormalizedMetricBase<CachedSmithWaterman<CharT1>>;

    template <typename InputIt2>
    size_t maximum(const detail::Range<InputIt2>& s2) const
    {
        return detail::smith_waterman_maximum(s1.size(), s2.size(), weights);
    }

    template <typename InputIt2>
    size_t _similarity(const detail::Range<InputIt2>& s2, size_t score_cutoff, size_t) const
    {
        return detail::smith_waterman_similarity(detail::make_range(s1), s2, weights, score_cutoff);
    }

    /* see detail::SmithWaterman::_normalized_distance */
    template <typename InputIt2>
    double _normalized_distance(const detail::Range<InputIt2>& s2, double score_cutoff,
                                double score_hint) const
    {
        if (maximum(s2) == 0 && s1.empty() != s2.empty()) return 1.0;

        return detail::CachedNormalizedMetricBase<CachedSmithWaterman<CharT1>>::_normalized_distance(
            s2, score_cutoff, score_hint);
    }

    std::vector<CharT1> s1;
    SmithWatermanWeightTable weights;
};

#ifdef RAPIDFUZZ_DEDUCTION_GUIDES
template <typename Sentence1>
explicit CachedSmithWaterman(const Sentence1& s1_, SmithWatermanWeightTable aWeights = {1, -1, -1})
    -> CachedSmithWaterman<char_type<Sentence1>>;

template <typename InputIt1>
CachedSmithWaterman(InputIt1 first1, InputIt1 last1, SmithWatermanWeightTable aWeights = {1, -1, -1})
    -> CachedSmithWaterman<iter_value_t<InputIt1>>;
#endif

} // namespace rapidfuzz

#include <array>
#include <limits>
#include <stdint.h>
#include <stdio.h>
#include <type_traits>
#include <unordered_set>

namespace rapidfuzz {
namespace detail {

/*
 * taken from https://stackoverflow.com/a/17251989
 */
template <typename T, typename U>
bool CanTypeFitValue(const U value)
{
    const intmax_t botT = intmax_t(std::numeric_limits<T>::min());
    const intmax_t botU = intmax_t(std::numeric_limits<U>::min());
    const uintmax_t topT = uintmax_t(std::numeric_limits<T>::max());
    const uintmax_t topU = uintmax_t(std::numeric_limits<U>::max());
    return !((botT > botU && value < static_cast<U>(botT)) || (topT < topU && value > static_cast<U>(topT)));
}

template <typename CharT1, size_t size = sizeof(CharT1)>
struct CharSet;

template <typename CharT1>
struct CharSet<CharT1, 1> {
    using UCharT1 = typename std::make_unsigned<CharT1>::type;

    std::array<bool, std::numeric_limits<UCharT1>::max() + 1> m_val;

    CharSet() : m_val{}
    {}

    void insert(CharT1 ch)
    {
        m_val[UCharT1(ch)] = true;
    }

    template <typename CharT2>
    bool find(CharT2 ch) const
    {
        if (!CanTypeFitValue<CharT1>(ch)) return false;

        return m_val[UCharT1(ch)];
    }
};

template <typename CharT1, size_t size>
struct CharSet {
    std::unordered_set<CharT1> m_val;

    CharSet() : m_val{}
    {}

    void insert(CharT1 ch)
    {
        m_val.insert(ch);
    }

    template <typename CharT2>
    bool find(CharT2 ch) const
    {
        if (!CanTypeFitValue<CharT1>(ch)) return false;

        return m_val.find(CharT1(ch)) != m_val.end();
    }
};

} // namespace detail
} // namespace rapidfuzz

namespace rapidfuzz {
namespace fuzz {

namespace fuzz_detail {
inline double ratio_from_norm_sim(double norm_sim, double score_cutoff)
{
    double score = norm_sim * 100.0;
    return (score >= score_cutoff) ? score : 0.0;
}
} /* namespace fuzz_detail */

/**
 * @defgroup Fuzz Fuzz
 * A collection of string matching algorithms from FuzzyWuzzy
 * @{
 */

/**
 * @brief Overload taking the sequences as iterator ranges `[first1, last1)` and `[first2, last2)`.
 * @ingroup Fuzz
 */
template <typename InputIt1, typename InputIt2>
double ratio(InputIt1 first1, InputIt1 last1, InputIt2 first2, InputIt2 last2, double score_cutoff = 0);

/**
 * @brief calculates a simple ratio between two strings
 *
 * @details
 * @code{.cpp}
 * // score is 96.55
 * double score = ratio("this is a test", "this is a test!")
 * @endcode
 *
 * @tparam Sentence1 This is a string that can be converted to
 * basic_string_view<char_type>
 * @tparam Sentence2 This is a string that can be converted to
 * basic_string_view<char_type>
 *
 * @param s1 string to compare with s2 (for type info check Template parameters
 * above)
 * @param s2 string to compare with s1 (for type info check Template parameters
 * above)
 * @param score_cutoff Optional argument for a score threshold between 0% and
 * 100%. Matches with a lower score than this number will not be returned.
 * Defaults to 0.
 *
 * @return returns the ratio between s1 and s2 or 0 when ratio < score_cutoff
 */
template <typename Sentence1, typename Sentence2>
double ratio(const Sentence1& s1, const Sentence2& s2, double score_cutoff = 0);

#ifdef RAPIDFUZZ_SIMD
namespace experimental {
template <int MaxLen>
struct MultiRatio {
public:
    explicit MultiRatio(size_t count) : input_count(count), scorer(count)
    {}

    size_t result_count() const
    {
        return scorer.result_count();
    }

    template <typename Sentence1>
    void insert(const Sentence1& s1_)
    {
        insert(detail::to_begin(s1_), detail::to_end(s1_));
    }

    template <typename InputIt1>
    void insert(InputIt1 first1, InputIt1 last1)
    {
        scorer.insert(first1, last1);
    }

    template <typename InputIt2>
    void similarity(double* scores, size_t score_count, InputIt2 first2, InputIt2 last2,
                    double score_cutoff = 0.0) const
    {
        similarity(scores, score_count, detail::make_range(first2, last2), score_cutoff);
    }

    template <typename Sentence2>
    void similarity(double* scores, size_t score_count, const Sentence2& s2, double score_cutoff = 0) const
    {
        scorer.normalized_similarity(scores, score_count, s2,
                                     detail::cutoff_percent_to_norm_sim(score_cutoff));

        for (size_t i = 0; i < input_count; ++i)
            scores[i] = fuzz_detail::ratio_from_norm_sim(scores[i], score_cutoff);
    }

private:
    size_t input_count;
    rapidfuzz::experimental::MultiIndel<MaxLen> scorer;
};
} /* namespace experimental */
#endif

/**
 * @brief Cached version of fuzz::ratio: stores the preprocessed first sequence, so it can be compared with
 * many sequences faster.
 *
 * @tparam CharT1 character type of the stored sequence
 */
template <typename CharT1>
struct CachedRatio {
    /**
     * @brief Overload taking the first sequence as iterator range `[first1, last1)`.
     */
    template <typename InputIt1>
    CachedRatio(InputIt1 first1, InputIt1 last1) : cached_indel(first1, last1)
    {}

    /**
     * @brief Preprocesses the first sequence.
     * @tparam Sentence1 sequence type with begin() and end()
     * @param s1 sequence that is compared with the sequences passed to `similarity`
     */
    template <typename Sentence1>
    explicit CachedRatio(const Sentence1& s1) : cached_indel(s1)
    {}

    /**
     * @brief Overload taking the second sequence as iterator range `[first2, last2)`.
     */
    template <typename InputIt2>
    double similarity(InputIt2 first2, InputIt2 last2, double score_cutoff = 0.0,
                      double score_hint = 0.0) const;

    /**
     * @brief Calculates the ratio between the stored sequence and `s2`.
     *
     * @tparam Sentence2 sequence type with begin() and end()
     * @param s2 second sequence
     * @param score_cutoff Score threshold between 0 and 100. For a ratio < score_cutoff 0 is returned
     * instead. Default is 0, which deactivates this behaviour.
     * @param score_hint Expected score. Only used to select a faster implementation, never changes the
     * result.
     * @return the ratio as a double between 0 and 100
     */
    template <typename Sentence2>
    double similarity(const Sentence2& s2, double score_cutoff = 0.0, double score_hint = 0.0) const;

    // private:
    CachedIndel<CharT1> cached_indel;
};

#ifdef RAPIDFUZZ_DEDUCTION_GUIDES
template <typename Sentence1>
CachedRatio(const Sentence1& s1) -> CachedRatio<char_type<Sentence1>>;

template <typename InputIt1>
CachedRatio(InputIt1 first1, InputIt1 last1) -> CachedRatio<iter_value_t<InputIt1>>;
#endif

/**
 * @brief Overload taking the sequences as iterator ranges `[first1, last1)` and `[first2, last2)`.
 * @ingroup Fuzz
 */
template <typename InputIt1, typename InputIt2>
ScoreAlignment<double> partial_ratio_alignment(InputIt1 first1, InputIt1 last1, InputIt2 first2,
                                               InputIt2 last2, double score_cutoff = 0);

/**
 * @brief calculates the fuzz::partial_ratio and the position of the best alignment
 *
 * @tparam Sentence1 This is a string that can be converted to
 * basic_string_view<char_type>
 * @tparam Sentence2 This is a string that can be converted to
 * basic_string_view<char_type>
 *
 * @param s1 string to compare with s2
 * @param s2 string to compare with s1
 * @param score_cutoff Optional argument for a score threshold between 0% and
 * 100%. Matches with a lower score than this number will not be returned.
 * Defaults to 0.
 *
 * @return the ratio as `score` and the aligned part of s1 (`src_start`, `src_end`)
 * and of s2 (`dest_start`, `dest_end`), or 0 as score when ratio < score_cutoff
 */
template <typename Sentence1, typename Sentence2>
ScoreAlignment<double> partial_ratio_alignment(const Sentence1& s1, const Sentence2& s2,
                                               double score_cutoff = 0);

/**
 * @brief Overload taking the sequences as iterator ranges `[first1, last1)` and `[first2, last2)`.
 * @ingroup Fuzz
 */
template <typename InputIt1, typename InputIt2>
double partial_ratio(InputIt1 first1, InputIt1 last1, InputIt2 first2, InputIt2 last2,
                     double score_cutoff = 0);

/**
 * @brief calculates the fuzz::ratio of the optimal string alignment
 *
 * @details
 * @code{.cpp}
 * // score is 100
 * double score = partial_ratio("this is a test", "this is a test!")
 * @endcode
 *
 * @tparam Sentence1 This is a string that can be converted to
 * basic_string_view<char_type>
 * @tparam Sentence2 This is a string that can be converted to
 * basic_string_view<char_type>
 *
 * @param s1 string to compare with s2 (for type info check Template parameters
 * above)
 * @param s2 string to compare with s1 (for type info check Template parameters
 * above)
 * @param score_cutoff Optional argument for a score threshold between 0% and
 * 100%. Matches with a lower score than this number will not be returned.
 * Defaults to 0.
 *
 * @return returns the ratio between s1 and s2 or 0 when ratio < score_cutoff
 */
template <typename Sentence1, typename Sentence2>
double partial_ratio(const Sentence1& s1, const Sentence2& s2, double score_cutoff = 0);

/**
 * @brief Cached version of fuzz::partial_ratio: stores the preprocessed first sequence, so it can be compared
 * with many sequences faster.
 *
 * @tparam CharT1 character type of the stored sequence
 */
template <typename CharT1>
struct CachedPartialRatio {
    template <typename>
    friend struct CachedWRatio;

    /**
     * @brief Overload taking the first sequence as iterator range `[first1, last1)`.
     */
    template <typename InputIt1>
    CachedPartialRatio(InputIt1 first1, InputIt1 last1);

    /**
     * @brief Preprocesses the first sequence.
     * @tparam Sentence1 sequence type with begin() and end()
     * @param s1_ sequence that is compared with the sequences passed to `similarity`
     */
    template <typename Sentence1>
    explicit CachedPartialRatio(const Sentence1& s1_)
        : CachedPartialRatio(detail::to_begin(s1_), detail::to_end(s1_))
    {}

    /**
     * @brief Overload taking the second sequence as iterator range `[first2, last2)`.
     */
    template <typename InputIt2>
    double similarity(InputIt2 first2, InputIt2 last2, double score_cutoff = 0.0,
                      double score_hint = 0.0) const;

    /**
     * @brief Calculates the ratio between the stored sequence and `s2`.
     *
     * @tparam Sentence2 sequence type with begin() and end()
     * @param s2 second sequence
     * @param score_cutoff Score threshold between 0 and 100. For a ratio < score_cutoff 0 is returned
     * instead. Default is 0, which deactivates this behaviour.
     * @param score_hint Expected score. Only used to select a faster implementation, never changes the
     * result.
     * @return the ratio as a double between 0 and 100
     */
    template <typename Sentence2>
    double similarity(const Sentence2& s2, double score_cutoff = 0.0, double score_hint = 0.0) const;

private:
    std::vector<CharT1> s1;
    rapidfuzz::detail::CharSet<CharT1> s1_char_set;
    CachedRatio<CharT1> cached_ratio;
};

#ifdef RAPIDFUZZ_DEDUCTION_GUIDES
template <typename Sentence1>
explicit CachedPartialRatio(const Sentence1& s1) -> CachedPartialRatio<char_type<Sentence1>>;

template <typename InputIt1>
CachedPartialRatio(InputIt1 first1, InputIt1 last1) -> CachedPartialRatio<iter_value_t<InputIt1>>;
#endif

/**
 * @brief Overload taking the sequences as iterator ranges `[first1, last1)` and `[first2, last2)`.
 * @ingroup Fuzz
 */
template <typename InputIt1, typename InputIt2>
double token_sort_ratio(InputIt1 first1, InputIt1 last1, InputIt2 first2, InputIt2 last2,
                        double score_cutoff = 0);

/**
 * @brief Sorts the words in the strings and calculates the fuzz::ratio between
 * them
 *
 * @details
 * @code{.cpp}
 * // score is 100
 * double score = token_sort_ratio("fuzzy wuzzy was a bear", "wuzzy fuzzy was a
 * bear")
 * @endcode
 *
 * @tparam Sentence1 This is a string that can be converted to
 * basic_string_view<char_type>
 * @tparam Sentence2 This is a string that can be converted to
 * basic_string_view<char_type>
 *
 * @param s1 string to compare with s2 (for type info check Template parameters
 * above)
 * @param s2 string to compare with s1 (for type info check Template parameters
 * above)
 * @param score_cutoff Optional argument for a score threshold between 0% and
 * 100%. Matches with a lower score than this number will not be returned.
 * Defaults to 0.
 *
 * @return returns the ratio between s1 and s2 or 0 when ratio < score_cutoff
 */
template <typename Sentence1, typename Sentence2>
double token_sort_ratio(const Sentence1& s1, const Sentence2& s2, double score_cutoff = 0);

#ifdef RAPIDFUZZ_SIMD
namespace experimental {
template <int MaxLen>
struct MultiTokenSortRatio {
public:
    explicit MultiTokenSortRatio(size_t count) : scorer(count)
    {}

    size_t result_count() const
    {
        return scorer.result_count();
    }

    template <typename Sentence1>
    void insert(const Sentence1& s1_)
    {
        insert(detail::to_begin(s1_), detail::to_end(s1_));
    }

    template <typename InputIt1>
    void insert(InputIt1 first1, InputIt1 last1)
    {
        scorer.insert(detail::sorted_split(first1, last1).join());
    }

    template <typename InputIt2>
    void similarity(double* scores, size_t score_count, InputIt2 first2, InputIt2 last2,
                    double score_cutoff = 0.0) const
    {
        scorer.similarity(scores, score_count, detail::sorted_split(first2, last2).join(), score_cutoff);
    }

    template <typename Sentence2>
    void similarity(double* scores, size_t score_count, const Sentence2& s2, double score_cutoff = 0) const
    {
        similarity(scores, score_count, detail::to_begin(s2), detail::to_end(s2), score_cutoff);
    }

private:
    MultiRatio<MaxLen> scorer;
};
} /* namespace experimental */
#endif

// todo CachedRatio speed for equal strings vs original implementation
/**
 * @brief Cached version of fuzz::token_sort_ratio: stores the preprocessed first sequence, so it can be
 * compared with many sequences faster.
 *
 * @tparam CharT1 character type of the stored sequence
 */
template <typename CharT1>
struct CachedTokenSortRatio {
    /**
     * @brief Overload taking the first sequence as iterator range `[first1, last1)`.
     */
    template <typename InputIt1>
    CachedTokenSortRatio(InputIt1 first1, InputIt1 last1)
        : s1_sorted(detail::sorted_split(first1, last1).join()), cached_ratio(s1_sorted)
    {}

    /**
     * @brief Preprocesses the first sequence.
     * @tparam Sentence1 sequence type with begin() and end()
     * @param s1 sequence that is compared with the sequences passed to `similarity`
     */
    template <typename Sentence1>
    explicit CachedTokenSortRatio(const Sentence1& s1)
        : CachedTokenSortRatio(detail::to_begin(s1), detail::to_end(s1))
    {}

    /**
     * @brief Overload taking the second sequence as iterator range `[first2, last2)`.
     */
    template <typename InputIt2>
    double similarity(InputIt2 first2, InputIt2 last2, double score_cutoff = 0.0,
                      double score_hint = 0.0) const;

    /**
     * @brief Calculates the ratio between the stored sequence and `s2`.
     *
     * @tparam Sentence2 sequence type with begin() and end()
     * @param s2 second sequence
     * @param score_cutoff Score threshold between 0 and 100. For a ratio < score_cutoff 0 is returned
     * instead. Default is 0, which deactivates this behaviour.
     * @param score_hint Expected score. Only used to select a faster implementation, never changes the
     * result.
     * @return the ratio as a double between 0 and 100
     */
    template <typename Sentence2>
    double similarity(const Sentence2& s2, double score_cutoff = 0.0, double score_hint = 0.0) const;

private:
    std::vector<CharT1> s1_sorted;
    CachedRatio<CharT1> cached_ratio;
};

#ifdef RAPIDFUZZ_DEDUCTION_GUIDES
template <typename Sentence1>
explicit CachedTokenSortRatio(const Sentence1& s1) -> CachedTokenSortRatio<char_type<Sentence1>>;

template <typename InputIt1>
CachedTokenSortRatio(InputIt1 first1, InputIt1 last1) -> CachedTokenSortRatio<iter_value_t<InputIt1>>;
#endif

/**
 * @brief Overload taking the sequences as iterator ranges `[first1, last1)` and `[first2, last2)`.
 * @ingroup Fuzz
 */
template <typename InputIt1, typename InputIt2>
double partial_token_sort_ratio(InputIt1 first1, InputIt1 last1, InputIt2 first2, InputIt2 last2,
                                double score_cutoff = 0);

/**
 * @brief Sorts the words in the strings and calculates the fuzz::partial_ratio
 * between them
 *
 *
 * @tparam Sentence1 This is a string that can be converted to
 * basic_string_view<char_type>
 * @tparam Sentence2 This is a string that can be converted to
 * basic_string_view<char_type>
 *
 * @param s1 string to compare with s2 (for type info check Template parameters
 * above)
 * @param s2 string to compare with s1 (for type info check Template parameters
 * above)
 * @param score_cutoff Optional argument for a score threshold between 0% and
 * 100%. Matches with a lower score than this number will not be returned.
 * Defaults to 0.
 *
 * @return returns the ratio between s1 and s2 or 0 when ratio < score_cutoff
 */
template <typename Sentence1, typename Sentence2>
double partial_token_sort_ratio(const Sentence1& s1, const Sentence2& s2, double score_cutoff = 0);

/**
 * @brief Cached version of fuzz::partial_token_sort_ratio: stores the preprocessed first sequence, so it can
 * be compared with many sequences faster.
 *
 * @tparam CharT1 character type of the stored sequence
 */
template <typename CharT1>
struct CachedPartialTokenSortRatio {
    /**
     * @brief Overload taking the first sequence as iterator range `[first1, last1)`.
     */
    template <typename InputIt1>
    CachedPartialTokenSortRatio(InputIt1 first1, InputIt1 last1)
        : s1_sorted(detail::sorted_split(first1, last1).join()), cached_partial_ratio(s1_sorted)
    {}

    /**
     * @brief Preprocesses the first sequence.
     * @tparam Sentence1 sequence type with begin() and end()
     * @param s1 sequence that is compared with the sequences passed to `similarity`
     */
    template <typename Sentence1>
    explicit CachedPartialTokenSortRatio(const Sentence1& s1)
        : CachedPartialTokenSortRatio(detail::to_begin(s1), detail::to_end(s1))
    {}

    /**
     * @brief Overload taking the second sequence as iterator range `[first2, last2)`.
     */
    template <typename InputIt2>
    double similarity(InputIt2 first2, InputIt2 last2, double score_cutoff = 0.0,
                      double score_hint = 0.0) const;

    /**
     * @brief Calculates the ratio between the stored sequence and `s2`.
     *
     * @tparam Sentence2 sequence type with begin() and end()
     * @param s2 second sequence
     * @param score_cutoff Score threshold between 0 and 100. For a ratio < score_cutoff 0 is returned
     * instead. Default is 0, which deactivates this behaviour.
     * @param score_hint Expected score. Only used to select a faster implementation, never changes the
     * result.
     * @return the ratio as a double between 0 and 100
     */
    template <typename Sentence2>
    double similarity(const Sentence2& s2, double score_cutoff = 0.0, double score_hint = 0.0) const;

private:
    std::vector<CharT1> s1_sorted;
    CachedPartialRatio<CharT1> cached_partial_ratio;
};

#ifdef RAPIDFUZZ_DEDUCTION_GUIDES
template <typename Sentence1>
explicit CachedPartialTokenSortRatio(const Sentence1& s1)
    -> CachedPartialTokenSortRatio<char_type<Sentence1>>;

template <typename InputIt1>
CachedPartialTokenSortRatio(InputIt1 first1, InputIt1 last1)
    -> CachedPartialTokenSortRatio<iter_value_t<InputIt1>>;
#endif

/**
 * @brief Overload taking the sequences as iterator ranges `[first1, last1)` and `[first2, last2)`.
 * @ingroup Fuzz
 */
template <typename InputIt1, typename InputIt2>
double token_set_ratio(InputIt1 first1, InputIt1 last1, InputIt2 first2, InputIt2 last2,
                       double score_cutoff = 0);

/**
 * @brief Compares the words in the strings based on unique and common words
 * between them using fuzz::ratio
 *
 * @details
 * @code{.cpp}
 * // score1 is 83.87
 * double score1 = token_sort_ratio("fuzzy was a bear", "fuzzy fuzzy was a
 * bear")
 * // score2 is 100
 * double score2 = token_set_ratio("fuzzy was a bear", "fuzzy fuzzy was a bear")
 * @endcode
 *
 * @tparam Sentence1 This is a string that can be converted to
 * basic_string_view<char_type>
 * @tparam Sentence2 This is a string that can be converted to
 * basic_string_view<char_type>
 *
 * @param s1 string to compare with s2 (for type info check Template parameters
 * above)
 * @param s2 string to compare with s1 (for type info check Template parameters
 * above)
 * @param score_cutoff Optional argument for a score threshold between 0% and
 * 100%. Matches with a lower score than this number will not be returned.
 * Defaults to 0.
 *
 * @return returns the ratio between s1 and s2 or 0 when ratio < score_cutoff
 */
template <typename Sentence1, typename Sentence2>
double token_set_ratio(const Sentence1& s1, const Sentence2& s2, double score_cutoff = 0);

/**
 * @brief Cached version of fuzz::token_set_ratio: stores the preprocessed first sequence, so it can be
 * compared with many sequences faster.
 *
 * @tparam CharT1 character type of the stored sequence
 */
template <typename CharT1>
struct CachedTokenSetRatio {
    /**
     * @brief Overload taking the first sequence as iterator range `[first1, last1)`.
     */
    template <typename InputIt1>
    CachedTokenSetRatio(InputIt1 first1, InputIt1 last1)
        : s1(first1, last1), tokens_s1(detail::sorted_split(s1.data(), s1.data() + s1.size()))
    {}

    /**
     * @brief Preprocesses the first sequence.
     * @tparam Sentence1 sequence type with begin() and end()
     * @param s1_ sequence that is compared with the sequences passed to `similarity`
     */
    template <typename Sentence1>
    explicit CachedTokenSetRatio(const Sentence1& s1_)
        : CachedTokenSetRatio(detail::to_begin(s1_), detail::to_end(s1_))
    {}

    /**
     * @brief Overload taking the second sequence as iterator range `[first2, last2)`.
     */
    template <typename InputIt2>
    double similarity(InputIt2 first2, InputIt2 last2, double score_cutoff = 0.0,
                      double score_hint = 0.0) const;

    /**
     * @brief Calculates the ratio between the stored sequence and `s2`.
     *
     * @tparam Sentence2 sequence type with begin() and end()
     * @param s2 second sequence
     * @param score_cutoff Score threshold between 0 and 100. For a ratio < score_cutoff 0 is returned
     * instead. Default is 0, which deactivates this behaviour.
     * @param score_hint Expected score. Only used to select a faster implementation, never changes the
     * result.
     * @return the ratio as a double between 0 and 100
     */
    template <typename Sentence2>
    double similarity(const Sentence2& s2, double score_cutoff = 0.0, double score_hint = 0.0) const;

private:
    std::vector<CharT1> s1;
    detail::SplittedSentenceView<const CharT1*> tokens_s1;
};

#ifdef RAPIDFUZZ_DEDUCTION_GUIDES
template <typename Sentence1>
explicit CachedTokenSetRatio(const Sentence1& s1) -> CachedTokenSetRatio<char_type<Sentence1>>;

template <typename InputIt1>
CachedTokenSetRatio(InputIt1 first1, InputIt1 last1) -> CachedTokenSetRatio<iter_value_t<InputIt1>>;
#endif

/**
 * @brief Overload taking the sequences as iterator ranges `[first1, last1)` and `[first2, last2)`.
 * @ingroup Fuzz
 */
template <typename InputIt1, typename InputIt2>
double partial_token_set_ratio(InputIt1 first1, InputIt1 last1, InputIt2 first2, InputIt2 last2,
                               double score_cutoff = 0);

/**
 * @brief Compares the words in the strings based on unique and common words
 * between them using fuzz::partial_ratio
 *
 * @tparam Sentence1 This is a string that can be converted to
 * basic_string_view<char_type>
 * @tparam Sentence2 This is a string that can be converted to
 * basic_string_view<char_type>
 *
 * @param s1 string to compare with s2 (for type info check Template parameters
 * above)
 * @param s2 string to compare with s1 (for type info check Template parameters
 * above)
 * @param score_cutoff Optional argument for a score threshold between 0% and
 * 100%. Matches with a lower score than this number will not be returned.
 * Defaults to 0.
 *
 * @return returns the ratio between s1 and s2 or 0 when ratio < score_cutoff
 */
template <typename Sentence1, typename Sentence2>
double partial_token_set_ratio(const Sentence1& s1, const Sentence2& s2, double score_cutoff = 0);

/**
 * @brief Cached version of fuzz::partial_token_set_ratio: stores the preprocessed first sequence, so it can
 * be compared with many sequences faster.
 *
 * @tparam CharT1 character type of the stored sequence
 */
template <typename CharT1>
struct CachedPartialTokenSetRatio {
    /**
     * @brief Overload taking the first sequence as iterator range `[first1, last1)`.
     */
    template <typename InputIt1>
    CachedPartialTokenSetRatio(InputIt1 first1, InputIt1 last1)
        : s1(first1, last1), tokens_s1(detail::sorted_split(s1.data(), s1.data() + s1.size()))
    {}

    /**
     * @brief Preprocesses the first sequence.
     * @tparam Sentence1 sequence type with begin() and end()
     * @param s1_ sequence that is compared with the sequences passed to `similarity`
     */
    template <typename Sentence1>
    explicit CachedPartialTokenSetRatio(const Sentence1& s1_)
        : CachedPartialTokenSetRatio(detail::to_begin(s1_), detail::to_end(s1_))
    {}

    /**
     * @brief Overload taking the second sequence as iterator range `[first2, last2)`.
     */
    template <typename InputIt2>
    double similarity(InputIt2 first2, InputIt2 last2, double score_cutoff = 0.0,
                      double score_hint = 0.0) const;

    /**
     * @brief Calculates the ratio between the stored sequence and `s2`.
     *
     * @tparam Sentence2 sequence type with begin() and end()
     * @param s2 second sequence
     * @param score_cutoff Score threshold between 0 and 100. For a ratio < score_cutoff 0 is returned
     * instead. Default is 0, which deactivates this behaviour.
     * @param score_hint Expected score. Only used to select a faster implementation, never changes the
     * result.
     * @return the ratio as a double between 0 and 100
     */
    template <typename Sentence2>
    double similarity(const Sentence2& s2, double score_cutoff = 0.0, double score_hint = 0.0) const;

private:
    std::vector<CharT1> s1;
    detail::SplittedSentenceView<const CharT1*> tokens_s1;
};

#ifdef RAPIDFUZZ_DEDUCTION_GUIDES
template <typename Sentence1>
explicit CachedPartialTokenSetRatio(const Sentence1& s1) -> CachedPartialTokenSetRatio<char_type<Sentence1>>;

template <typename InputIt1>
CachedPartialTokenSetRatio(InputIt1 first1, InputIt1 last1)
    -> CachedPartialTokenSetRatio<iter_value_t<InputIt1>>;
#endif

/**
 * @brief Overload taking the sequences as iterator ranges `[first1, last1)` and `[first2, last2)`.
 * @ingroup Fuzz
 */
template <typename InputIt1, typename InputIt2>
double token_ratio(InputIt1 first1, InputIt1 last1, InputIt2 first2, InputIt2 last2, double score_cutoff = 0);

/**
 * @brief Helper method that returns the maximum of fuzz::token_set_ratio and
 * fuzz::token_sort_ratio (faster than manually executing the two functions)
 *
 * @tparam Sentence1 This is a string that can be converted to
 * basic_string_view<char_type>
 * @tparam Sentence2 This is a string that can be converted to
 * basic_string_view<char_type>
 *
 * @param s1 string to compare with s2 (for type info check Template parameters
 * above)
 * @param s2 string to compare with s1 (for type info check Template parameters
 * above)
 * @param score_cutoff Optional argument for a score threshold between 0% and
 * 100%. Matches with a lower score than this number will not be returned.
 * Defaults to 0.
 *
 * @return returns the ratio between s1 and s2 or 0 when ratio < score_cutoff
 */
template <typename Sentence1, typename Sentence2>
double token_ratio(const Sentence1& s1, const Sentence2& s2, double score_cutoff = 0);

/**
 * @brief Cached version of fuzz::token_ratio: stores the preprocessed first sequence, so it can be compared
 * with many sequences faster.
 *
 * @tparam CharT1 character type of the stored sequence
 */
template <typename CharT1>
struct CachedTokenRatio {
    /**
     * @brief Overload taking the first sequence as iterator range `[first1, last1)`.
     */
    template <typename InputIt1>
    CachedTokenRatio(InputIt1 first1, InputIt1 last1)
        : s1(first1, last1),
          s1_tokens(detail::sorted_split(s1.data(), s1.data() + s1.size())),
          s1_sorted(s1_tokens.join()),
          cached_ratio_s1_sorted(s1_sorted)
    {}

    /**
     * @brief Preprocesses the first sequence.
     * @tparam Sentence1 sequence type with begin() and end()
     * @param s1_ sequence that is compared with the sequences passed to `similarity`
     */
    template <typename Sentence1>
    explicit CachedTokenRatio(const Sentence1& s1_)
        : CachedTokenRatio(detail::to_begin(s1_), detail::to_end(s1_))
    {}

    /**
     * @brief Overload taking the second sequence as iterator range `[first2, last2)`.
     */
    template <typename InputIt2>
    double similarity(InputIt2 first2, InputIt2 last2, double score_cutoff = 0.0,
                      double score_hint = 0.0) const;

    /**
     * @brief Calculates the ratio between the stored sequence and `s2`.
     *
     * @tparam Sentence2 sequence type with begin() and end()
     * @param s2 second sequence
     * @param score_cutoff Score threshold between 0 and 100. For a ratio < score_cutoff 0 is returned
     * instead. Default is 0, which deactivates this behaviour.
     * @param score_hint Expected score. Only used to select a faster implementation, never changes the
     * result.
     * @return the ratio as a double between 0 and 100
     */
    template <typename Sentence2>
    double similarity(const Sentence2& s2, double score_cutoff = 0.0, double score_hint = 0.0) const;

private:
    std::vector<CharT1> s1;
    detail::SplittedSentenceView<const CharT1*> s1_tokens;
    std::vector<CharT1> s1_sorted;
    CachedRatio<CharT1> cached_ratio_s1_sorted;
};

#ifdef RAPIDFUZZ_DEDUCTION_GUIDES
template <typename Sentence1>
explicit CachedTokenRatio(const Sentence1& s1) -> CachedTokenRatio<char_type<Sentence1>>;

template <typename InputIt1>
CachedTokenRatio(InputIt1 first1, InputIt1 last1) -> CachedTokenRatio<iter_value_t<InputIt1>>;
#endif

/**
 * @brief Overload taking the sequences as iterator ranges `[first1, last1)` and `[first2, last2)`.
 * @ingroup Fuzz
 */
template <typename InputIt1, typename InputIt2>
double partial_token_ratio(InputIt1 first1, InputIt1 last1, InputIt2 first2, InputIt2 last2,
                           double score_cutoff = 0);

/**
 * @brief Helper method that returns the maximum of
 * fuzz::partial_token_set_ratio and fuzz::partial_token_sort_ratio (faster than
 * manually executing the two functions)
 *
 * @tparam Sentence1 This is a string that can be converted to
 * basic_string_view<char_type>
 * @tparam Sentence2 This is a string that can be converted to
 * basic_string_view<char_type>
 *
 * @param s1 string to compare with s2 (for type info check Template parameters
 * above)
 * @param s2 string to compare with s1 (for type info check Template parameters
 * above)
 * @param score_cutoff Optional argument for a score threshold between 0% and
 * 100%. Matches with a lower score than this number will not be returned.
 * Defaults to 0.
 *
 * @return returns the ratio between s1 and s2 or 0 when ratio < score_cutoff
 */
template <typename Sentence1, typename Sentence2>
double partial_token_ratio(const Sentence1& s1, const Sentence2& s2, double score_cutoff = 0);

/**
 * @brief Cached version of fuzz::partial_token_ratio: stores the preprocessed first sequence, so it can be
 * compared with many sequences faster.
 *
 * @tparam CharT1 character type of the stored sequence
 */
template <typename CharT1>
struct CachedPartialTokenRatio {
    /**
     * @brief Overload taking the first sequence as iterator range `[first1, last1)`.
     */
    template <typename InputIt1>
    CachedPartialTokenRatio(InputIt1 first1, InputIt1 last1)
        : s1(first1, last1),
          tokens_s1(detail::sorted_split(s1.data(), s1.data() + s1.size())),
          s1_sorted(tokens_s1.join())
    {}

    /**
     * @brief Preprocesses the first sequence.
     * @tparam Sentence1 sequence type with begin() and end()
     * @param s1_ sequence that is compared with the sequences passed to `similarity`
     */
    template <typename Sentence1>
    explicit CachedPartialTokenRatio(const Sentence1& s1_)
        : CachedPartialTokenRatio(detail::to_begin(s1_), detail::to_end(s1_))
    {}

    /**
     * @brief Overload taking the second sequence as iterator range `[first2, last2)`.
     */
    template <typename InputIt2>
    double similarity(InputIt2 first2, InputIt2 last2, double score_cutoff = 0.0,
                      double score_hint = 0.0) const;

    /**
     * @brief Calculates the ratio between the stored sequence and `s2`.
     *
     * @tparam Sentence2 sequence type with begin() and end()
     * @param s2 second sequence
     * @param score_cutoff Score threshold between 0 and 100. For a ratio < score_cutoff 0 is returned
     * instead. Default is 0, which deactivates this behaviour.
     * @param score_hint Expected score. Only used to select a faster implementation, never changes the
     * result.
     * @return the ratio as a double between 0 and 100
     */
    template <typename Sentence2>
    double similarity(const Sentence2& s2, double score_cutoff = 0.0, double score_hint = 0.0) const;

private:
    std::vector<CharT1> s1;
    detail::SplittedSentenceView<const CharT1*> tokens_s1;
    std::vector<CharT1> s1_sorted;
};

#ifdef RAPIDFUZZ_DEDUCTION_GUIDES
template <typename Sentence1>
explicit CachedPartialTokenRatio(const Sentence1& s1) -> CachedPartialTokenRatio<char_type<Sentence1>>;

template <typename InputIt1>
CachedPartialTokenRatio(InputIt1 first1, InputIt1 last1) -> CachedPartialTokenRatio<iter_value_t<InputIt1>>;
#endif

/**
 * @brief Overload taking the sequences as iterator ranges `[first1, last1)` and `[first2, last2)`.
 * @ingroup Fuzz
 */
template <typename InputIt1, typename InputIt2>
double WRatio(InputIt1 first1, InputIt1 last1, InputIt2 first2, InputIt2 last2, double score_cutoff = 0);

/**
 * @brief Calculates a weighted ratio based on the other ratio algorithms
 *
 * @tparam Sentence1 This is a string that can be converted to
 * basic_string_view<char_type>
 * @tparam Sentence2 This is a string that can be converted to
 * basic_string_view<char_type>
 *
 * @param s1 string to compare with s2 (for type info check Template parameters
 * above)
 * @param s2 string to compare with s1 (for type info check Template parameters
 * above)
 * @param score_cutoff Optional argument for a score threshold between 0% and
 * 100%. Matches with a lower score than this number will not be returned.
 * Defaults to 0.
 *
 * @return returns the ratio between s1 and s2 or 0 when ratio < score_cutoff
 */
template <typename Sentence1, typename Sentence2>
double WRatio(const Sentence1& s1, const Sentence2& s2, double score_cutoff = 0);

/**
 * @brief Cached version of fuzz::WRatio: stores the preprocessed first sequence, so it can be compared with
 * many sequences faster.
 *
 * @tparam CharT1 character type of the stored sequence
 */
template <typename CharT1>
struct CachedWRatio {
    /**
     * @brief Overload taking the first sequence as iterator range `[first1, last1)`.
     */
    template <typename InputIt1>
    CachedWRatio(InputIt1 first1, InputIt1 last1);

    /**
     * @brief Preprocesses the first sequence.
     * @tparam Sentence1 sequence type with begin() and end()
     * @param s1_ sequence that is compared with the sequences passed to `similarity`
     */
    template <typename Sentence1>
    explicit CachedWRatio(const Sentence1& s1_) : CachedWRatio(detail::to_begin(s1_), detail::to_end(s1_))
    {}

    /**
     * @brief Overload taking the second sequence as iterator range `[first2, last2)`.
     */
    template <typename InputIt2>
    double similarity(InputIt2 first2, InputIt2 last2, double score_cutoff = 0.0,
                      double score_hint = 0.0) const;

    /**
     * @brief Calculates the ratio between the stored sequence and `s2`.
     *
     * @tparam Sentence2 sequence type with begin() and end()
     * @param s2 second sequence
     * @param score_cutoff Score threshold between 0 and 100. For a ratio < score_cutoff 0 is returned
     * instead. Default is 0, which deactivates this behaviour.
     * @param score_hint Expected score. Only used to select a faster implementation, never changes the
     * result.
     * @return the ratio as a double between 0 and 100
     */
    template <typename Sentence2>
    double similarity(const Sentence2& s2, double score_cutoff = 0.0, double score_hint = 0.0) const;

private:
    // todo somehow implement this using other ratios with creating PatternMatchVector
    // multiple times
    std::vector<CharT1> s1;
    CachedPartialRatio<CharT1> cached_partial_ratio;
    detail::SplittedSentenceView<const CharT1*> tokens_s1;
    std::vector<CharT1> s1_sorted;
    rapidfuzz::detail::BlockPatternMatchVector blockmap_s1_sorted;
};

#ifdef RAPIDFUZZ_DEDUCTION_GUIDES
template <typename Sentence1>
explicit CachedWRatio(const Sentence1& s1) -> CachedWRatio<char_type<Sentence1>>;

template <typename InputIt1>
CachedWRatio(InputIt1 first1, InputIt1 last1) -> CachedWRatio<iter_value_t<InputIt1>>;
#endif

/**
 * @brief Overload taking the sequences as iterator ranges `[first1, last1)` and `[first2, last2)`.
 * @ingroup Fuzz
 */
template <typename InputIt1, typename InputIt2>
double QRatio(InputIt1 first1, InputIt1 last1, InputIt2 first2, InputIt2 last2, double score_cutoff = 0);

/**
 * @brief Calculates a quick ratio between two strings using fuzz.ratio
 *
 * @tparam Sentence1 This is a string that can be converted to
 * basic_string_view<char_type>
 * @tparam Sentence2 This is a string that can be converted to
 * basic_string_view<char_type>
 *
 * @param s1 string to compare with s2 (for type info check Template parameters
 * above)
 * @param s2 string to compare with s1 (for type info check Template parameters
 * above)
 * @param score_cutoff Optional argument for a score threshold between 0% and
 * 100%. Matches with a lower score than this number will not be returned.
 * Defaults to 0.
 *
 * @return returns the ratio between s1 and s2 or 0 when ratio < score_cutoff
 */
template <typename Sentence1, typename Sentence2>
double QRatio(const Sentence1& s1, const Sentence2& s2, double score_cutoff = 0);

#ifdef RAPIDFUZZ_SIMD
namespace experimental {
template <int MaxLen>
struct MultiQRatio {
public:
    explicit MultiQRatio(size_t count) : scorer(count)
    {}

    size_t result_count() const
    {
        return scorer.result_count();
    }

    template <typename Sentence1>
    void insert(const Sentence1& s1_)
    {
        insert(detail::to_begin(s1_), detail::to_end(s1_));
    }

    template <typename InputIt1>
    void insert(InputIt1 first1, InputIt1 last1)
    {
        scorer.insert(first1, last1);
        str_lens.push_back(static_cast<size_t>(std::distance(first1, last1)));
    }

    template <typename InputIt2>
    void similarity(double* scores, size_t score_count, InputIt2 first2, InputIt2 last2,
                    double score_cutoff = 0.0) const
    {
        similarity(scores, score_count, detail::make_range(first2, last2), score_cutoff);
    }

    template <typename Sentence2>
    void similarity(double* scores, size_t score_count, const Sentence2& s2, double score_cutoff = 0) const
    {
        auto s2_ = detail::make_range(s2);
        if (s2_.empty()) {
            for (size_t i = 0; i < str_lens.size(); ++i)
                scores[i] = 0;

            return;
        }

        scorer.similarity(scores, score_count, s2, score_cutoff);

        for (size_t i = 0; i < str_lens.size(); ++i)
            if (str_lens[i] == 0) scores[i] = 0;
    }

private:
    std::vector<size_t> str_lens;
    MultiRatio<MaxLen> scorer;
};
} /* namespace experimental */
#endif

/**
 * @brief Cached version of fuzz::QRatio: stores the preprocessed first sequence, so it can be compared with
 * many sequences faster.
 *
 * @tparam CharT1 character type of the stored sequence
 */
template <typename CharT1>
struct CachedQRatio {
    /**
     * @brief Overload taking the first sequence as iterator range `[first1, last1)`.
     */
    template <typename InputIt1>
    CachedQRatio(InputIt1 first1, InputIt1 last1) : s1(first1, last1), cached_ratio(first1, last1)
    {}

    /**
     * @brief Preprocesses the first sequence.
     * @tparam Sentence1 sequence type with begin() and end()
     * @param s1_ sequence that is compared with the sequences passed to `similarity`
     */
    template <typename Sentence1>
    explicit CachedQRatio(const Sentence1& s1_) : CachedQRatio(detail::to_begin(s1_), detail::to_end(s1_))
    {}

    /**
     * @brief Overload taking the second sequence as iterator range `[first2, last2)`.
     */
    template <typename InputIt2>
    double similarity(InputIt2 first2, InputIt2 last2, double score_cutoff = 0.0,
                      double score_hint = 0.0) const;

    /**
     * @brief Calculates the ratio between the stored sequence and `s2`.
     *
     * @tparam Sentence2 sequence type with begin() and end()
     * @param s2 second sequence
     * @param score_cutoff Score threshold between 0 and 100. For a ratio < score_cutoff 0 is returned
     * instead. Default is 0, which deactivates this behaviour.
     * @param score_hint Expected score. Only used to select a faster implementation, never changes the
     * result.
     * @return the ratio as a double between 0 and 100
     */
    template <typename Sentence2>
    double similarity(const Sentence2& s2, double score_cutoff = 0.0, double score_hint = 0.0) const;

private:
    std::vector<CharT1> s1;
    CachedRatio<CharT1> cached_ratio;
};

#ifdef RAPIDFUZZ_DEDUCTION_GUIDES
template <typename Sentence1>
explicit CachedQRatio(const Sentence1& s1) -> CachedQRatio<char_type<Sentence1>>;

template <typename InputIt1>
CachedQRatio(InputIt1 first1, InputIt1 last1) -> CachedQRatio<iter_value_t<InputIt1>>;
#endif

/**@}*/

} // namespace fuzz
} // namespace rapidfuzz

/*
 * Semi-local LCS (seaweed combing, Tiskin 2008, "Semi-local string comparison: algorithmic
 * techniques and applications", Algorithm 5.1) of s1 against every prefix, window of length
 * len1 and suffix of s2. Requires len1 <= len2. Runs in O(len1 * len2) time and
 * O(len1 + len2) memory, independent of any score cutoff.
 *
 * Seaweeds are strands that travel through the LCS alignment grid (rows = s1, columns = s2).
 * Strand ids 0..len1-1 enter from the left, ids len1..len1+len2-1 enter from the top.
 * After combing, lcs(s1, s2[i:j]) = (j - i) - #{strands that enter from the top in columns
 * [i, j) and leave at the bottom in columns [i, j)}. Sliding this count over s2 takes O(1)
 * per step.
 *
 * Layout of this file:
 *   1. SeaweedTraits          what differs between the SIMD backends and the scalar fallback
 *   2. seaweed_comb_*         the combing, in three variants (scalar, SIMD diagonals, SIMD registers)
 *   3. seaweed_comb           picks the variant
 *   4. SeaweedWorkspace,      the memory of one call and the input of the comb
 *      seaweed_char_ids
 *   5. SeaweedLcs             combs and turns the strands into LCS tables
 */

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <type_traits>
#include <vector>

namespace rapidfuzz {
namespace detail {

/* ------------------------------------------------------------------------------------------------------
 * 1. Backend traits
 * ------------------------------------------------------------------------------------------------------ */

#ifdef RAPIDFUZZ_SIMD
#    ifdef RAPIDFUZZ_AVX2
namespace seaweed_simd = ::rapidfuzz::detail::simd_avx2;
#    elif defined(RAPIDFUZZ_NEON)
namespace seaweed_simd = ::rapidfuzz::detail::simd_neon;
#    else
namespace seaweed_simd = ::rapidfuzz::detail::simd_sse2;
#    endif

/* The type of the strands (and characters). SSE2 only has a signed max (the unsigned one is SSE4.1, and there
 * is no 32 bit one at all), so there the strands are signed. AVX2 and NEON have unsigned versions. */
#    if defined(RAPIDFUZZ_AVX2) || defined(RAPIDFUZZ_NEON)
using SeaweedStrand16 = uint16_t;
using SeaweedStrand32 = uint32_t;
#    else
using SeaweedStrand16 = int16_t;
using SeaweedStrand32 = int32_t;
#    endif

template <typename T>
using SeaweedVec = seaweed_simd::native_simd<T>;
#else
using SeaweedStrand16 = uint16_t;
using SeaweedStrand32 = uint32_t;
#endif

/* T is the type of the strands and characters: SeaweedStrand16 or SeaweedStrand32. The scalar comb has no
 * vectors, which makes every size below that depends on lanes() zero. */
template <typename T>
struct SeaweedTraits {
#ifdef RAPIDFUZZ_SIMD
    using Vec = SeaweedVec<T>;

    static constexpr size_t lanes()
    {
        return Vec::size;
    }
#else
    static constexpr size_t lanes()
    {
        return 0;
    }
#endif

    /* The strands are numbered 0 .. len1 + len2 - 1 and have to fit into the lanes. */
    static constexpr uint64_t max_strands()
    {
        return uint64_t(std::numeric_limits<T>::max()) + 1;
    }

    /* h, v and s1_rev have to be readable and writable for this many elements after their end, since the
     * last vector of a diagonal usually covers cells that are not part of it */
    static constexpr size_t padding()
    {
        return lanes();
    }

    /* s2 has to be readable for this many elements before and after it, see seaweed_comb_registers */
    static constexpr size_t s2_padding()
    {
        return 4 * lanes();
    }

    /* number of rows that seaweed_comb_registers supports */
    static constexpr size_t register_rows()
    {
        return 4 * lanes();
    }
};

/* ------------------------------------------------------------------------------------------------------
 * 2. The combing
 *
 * All variants take the characters as ids of the same width as the strands, so
 * the comparison is a single lane compare. T is SeaweedStrand16 or SeaweedStrand32, and the strands (< len1 +
 * len2) have to be below SeaweedTraits<T>::max_strands(). s1 is passed reversed. h[len1 - 1 - i] / v[j] hold
 * the strand leaving row i to the right / column j at the bottom.
 * ------------------------------------------------------------------------------------------------------ */

template <typename T>
void seaweed_init_strands(size_t len1, size_t len2, T* h, T* v)
{
    for (size_t i = 0; i < len1; ++i)
        h[i] = static_cast<T>(i);
    for (size_t j = 0; j < len2; ++j)
        v[j] = static_cast<T>(len1 + j);
}

/* The cells of anti-diagonal d are independent of each other and contiguous in memory (s1 is reversed):
 * cell k of the diagonal combs s1_rev[row + k] against s2[col + k], with the strands h[row + k] and
 * v[col + k]. */
struct SeaweedDiagonal {
    size_t col;
    size_t count;
    size_t row;

    SeaweedDiagonal(size_t d, size_t len1, size_t len2)
        : col((d + 1 > len1) ? d + 1 - len1 : 0), count(std::min(d + 1, len2) - col), row(col + len1 - 1 - d)
    {}
};

/* Plain combing, one anti-diagonal at a time. Without SIMD this relies on the auto-vectorizer.
 * On a match the strands pass straight through (swap). On a mismatch they cross unless they already
 * crossed before, which gives (min, max). Only for unsigned strands. */
template <typename T>
void seaweed_comb_scalar(const T* s1_rev, const T* s2, size_t len1, size_t len2, T* h, T* v)
{
    /* the all ones mask of a match is the maximum of T only for unsigned types */
    static_assert(std::is_unsigned<T>::value, "seaweed_comb_scalar needs unsigned strands");

    seaweed_init_strands(len1, len2, h, v);

    for (size_t d = 0; d + 1 < len1 + len2; ++d) {
        const SeaweedDiagonal diag(d, len1, len2);
        T* hp = h + diag.row;
        T* vp = v + diag.col;
        const T* ap = s1_rev + diag.row;
        const T* bp = s2 + diag.col;

        for (size_t k = 0; k < diag.count; ++k) {
            T hs = hp[k];
            T vs = vp[k];
            /* all ones on a match */
            T mask = static_cast<T>(T(0) - static_cast<T>(ap[k] == bp[k]));
            hp[k] = std::min(static_cast<T>(hs | mask), vs);
            vp[k] = std::max(static_cast<T>(vs & ~mask), hs);
        }
    }
}

#ifdef RAPIDFUZZ_SIMD

/* Like seaweed_comb_scalar, but a whole vector of cells of a diagonal is processed at once.
 *
 * Either way the cell outputs the same two strands, possibly swapped, so only the new v is needed:
 *   new_v = match ? hs : max(hs, vs) = max(vs & ~match, hs)      (match is all ones on a match)
 * The lanes in which the strands swap are those where new_v differs from vs, so that
 *   new_h = hs ^ swap and new_v = vs ^ swap.
 * The max is signed with SSE2, which is fine since the strands are signed there (SeaweedStrand16/32), and
 * since vs & ~match is either vs or 0. Note that the library's andnot(a, b) is a & ~b (unlike
 * _mm_andnot_si128).
 *
 * The padding of v may be overwritten, the padding of the other arrays is not modified. */
template <typename T>
void seaweed_comb_simd(const T* s1_rev, const T* s2, size_t len1, size_t len2, T* h, T* v)
{
    using Traits = SeaweedTraits<T>;
    using Vec = typename Traits::Vec;

    seaweed_init_strands(len1, len2, h, v);

    T iota[Vec::size];
    for (size_t i = 0; i < Vec::size; ++i)
        iota[i] = static_cast<T>(i);
    const Vec lane_index(iota);

    /* lanes in which the strands of the cells swap */
    auto swap_mask = [](const Vec& hs, const Vec& vs, const Vec& match) {
        Vec new_v = seaweed_simd::andnot(vs, match).max(hs);
        return new_v ^ vs;
    };

    for (size_t d = 0; d + 1 < len1 + len2; ++d) {
        const SeaweedDiagonal diag(d, len1, len2);
        T* hp = h + diag.row;
        T* vp = v + diag.col;
        const T* ap = s1_rev + diag.row;
        const T* bp = s2 + diag.col;

        size_t k = 0;
        for (; k + Vec::size <= diag.count; k += Vec::size) {
            Vec hs(hp + k);
            Vec vs(vp + k);
            Vec swap = swap_mask(hs, vs, Vec(ap + k) == Vec(bp + k));
            (hs ^ swap).storeu(hp + k);
            (vs ^ swap).storeu(vp + k);
        }

        if (k < diag.count) {
            /* last vector: the lanes beyond the diagonal do not swap, so they keep their old value */
            Vec hs(hp + k);
            Vec vs(vp + k);
            Vec swap = swap_mask(hs, vs, Vec(ap + k) == Vec(bp + k)) &
                       (lane_index < Vec(static_cast<T>(diag.count - k)));
            (hs ^ swap).storeu(hp + k);
            (vs ^ swap).storeu(vp + k);
        }
    }
}

/* Variant of the SIMD comb for up to N <= 4 vectors of rows (64 rows with 16 bit strands on AVX2). Each
 * step of seaweed_comb_simd stores the strands of a diagonal and loads them shifted by one lane in the
 * next step, which the CPU cannot forward from the store buffer, so a step takes about as long as that
 * round trip however few cells it has. Here the strands stay in registers instead: lane l holds row
 * len1 - 1 - l, so the strands that move to the next row only have to be shifted down by one lane
 * (shift_down). The characters of s2 are loaded from memory in the order the diagonals reach them.
 *
 * Lanes beyond the last row are "virtual rows above the first row": they hold the strands of the columns
 * that are going to enter, and never match. Rows that have not started yet hold a strand that is larger
 * than every other one (inert), which every cell passes on. Cells outside of the grid are not allowed to
 * match, since that would swap strands in a row. All strands in the vectors stay below max_strands, which
 * is why the grid is only supported while len1 + len2 + register_rows() is below it.
 *
 * Needs s2 to be readable for SeaweedTraits<T>::s2_padding() elements before and after it. */
template <typename T, size_t N>
void seaweed_comb_registers_n(const T* s1_rev, const T* s2, size_t len1, size_t len2, T* h, T* v)
{
    using Traits = SeaweedTraits<T>;
    using Vec = typename Traits::Vec;
    constexpr size_t S = Vec::size;
    constexpr size_t L = N * S; /* number of lanes, rows + virtual rows */
    const T inert = static_cast<T>(Traits::max_strands() - 1);

    /* The state has to stay in local variables: as members of an object that is not completely inlined,
     * clang keeps it in memory, since the stores to v may alias it. */
    T tmp[L];
    Vec chars[N]; /* characters of s1 */
    Vec hs[N];    /* strand moving right in the row of every lane */
    Vec vs[N];    /* strand moving down in the column of every lane */
    detail::unroll<size_t, N>([&](size_t r) { chars[r] = Vec(s1_rev + r * S); });

    for (size_t l = 0; l < L; ++l)
        tmp[l] = (l < len1) ? static_cast<T>(l) : T(0);
    detail::unroll<size_t, N>([&](size_t r) { hs[r] = Vec(tmp + r * S); });

    for (size_t l = 0; l < L; ++l)
        tmp[l] = (l + 1 >= len1) ? static_cast<T>(l + 1) : inert;
    detail::unroll<size_t, N>([&](size_t r) { vs[r] = Vec(tmp + r * S); });

    for (size_t l = 0; l < S; ++l)
        tmp[l] = static_cast<T>(l);
    const Vec lane_index(tmp);
    /* lanes of the last vector that are rows */
    const Vec real_last = lane_index < Vec(static_cast<T>(len1 - (N - 1) * S));
    const Vec one(static_cast<T>(1));
    /* the strand that enters the top lane at the next step */
    Vec next_strand(static_cast<T>(L + 1));

    /* The new v is the next link of the dependency chain, so it is assigned directly instead of through
     * the swap mask (which would only be cancelled again by a compiler that notices). */
    auto update = [&](size_t r, const Vec& match) {
        Vec new_v = seaweed_simd::andnot(vs[r], match).max(hs[r]);
        hs[r] = hs[r] ^ vs[r] ^ new_v;
        vs[r] = new_v;
    };

    /* the cells of vector r on diagonal d that match. The characters of s2 are loaded from memory in
     * the order the diagonals reach them. */
    auto matches = [&](size_t d, size_t r) {
        Vec match = Vec(s2 + (d + r * S) - (len1 - 1)) == chars[r];
        return (r == N - 1) ? (match & real_last) : match;
    };

    /* Combs the diagonal d. All cells are inside of the grid. */
    auto step = [&](size_t d) { detail::unroll<size_t, N>([&](size_t r) { update(r, matches(d, r)); }); };

    /* Combs the diagonal d, where cells outside of the grid are not allowed to match, since that would
     * swap strands in a row. The lanes in [lo, hi) are the cells inside of the grid. */
    auto step_masked = [&](size_t d) {
        const Vec lo(d + 1 < len1 ? static_cast<T>(len1 - 1 - d) : T(0));
        const Vec hi(d >= len2 ? static_cast<T>(len2 + len1 - 1 - d) : static_cast<T>(L));
        detail::unroll<size_t, N>([&](size_t r) {
            Vec lane = lane_index + Vec(static_cast<T>(r * S));
            update(r, matches(d, r) & (lane >= lo) & (lane < hi));
        });
    };

    /* the strands move on to the next row */
    auto shift_down = [&]() {
        detail::unroll<size_t, N - 1>([&](size_t r) { vs[r] = vs[r].shift_down(vs[r + 1]); });
        vs[N - 1] = vs[N - 1].shift_down(next_strand);
        next_strand += one;
    };

    /* lane 0 is the strand leaving the last row, the following lanes are overwritten in later steps */
    auto store = [&](size_t d) { vs[0].storeu(v + (d + 1 - len1)); };

    /* the splitting into three loops keeps the masks out of the loop in the middle, where all the cells
     * are inside of the grid. Without a column that has left the last row there is nothing to store. */
    const size_t steps = len1 + len2 - 1;
    const size_t head = len1 - 1;
    const size_t middle_end = std::max(head, len2);
    size_t d = 0;

    for (; d < head; ++d) {
        step_masked(d);
        shift_down();
    }

    for (; d < middle_end; ++d) {
        step(d);
        store(d);
        shift_down();
    }

    for (; d < steps; ++d) {
        step_masked(d);
        store(d);
        shift_down();
    }

    /* the strands that left the rows to the right */
    detail::unroll<size_t, N>([&](size_t r) { hs[r].storeu(tmp + r * S); });
    for (size_t l = 0; l < len1; ++l)
        h[l] = tmp[l];
}

/* returns false when the grid is not supported, which is when it has more than 4 vectors of rows or the
 * strands in the lanes above the first row would not fit anymore */
template <typename T>
bool seaweed_comb_registers(const T* s1_rev, const T* s2, size_t len1, size_t len2, T* h, T* v)
{
    using Traits = SeaweedTraits<T>;
    constexpr size_t S = Traits::lanes();
    if (len1 == 0 || len1 > Traits::register_rows() ||
        len1 + len2 + Traits::register_rows() >= Traits::max_strands())
        return false;

    switch ((len1 + S - 1) / S) {
    case 1: seaweed_comb_registers_n<T, 1>(s1_rev, s2, len1, len2, h, v); break;
    case 2: seaweed_comb_registers_n<T, 2>(s1_rev, s2, len1, len2, h, v); break;
    case 3: seaweed_comb_registers_n<T, 3>(s1_rev, s2, len1, len2, h, v); break;
    default: seaweed_comb_registers_n<T, 4>(s1_rev, s2, len1, len2, h, v); break;
    }
    return true;
}

#endif /* RAPIDFUZZ_SIMD */

/* ------------------------------------------------------------------------------------------------------
 * 3. Dispatch
 *
 * The arrays have to be padded, see SeaweedTraits<T>::padding() (h, v, s1_rev) and
 * SeaweedTraits<T>::s2_padding() (s2, before and after).
 * ------------------------------------------------------------------------------------------------------ */
template <typename T>
void seaweed_comb(const T* s1_rev, const T* s2, size_t len1, size_t len2, T* h, T* v)
{
#ifdef RAPIDFUZZ_SIMD
    if (seaweed_comb_registers<T>(s1_rev, s2, len1, len2, h, v)) return;
    seaweed_comb_simd<T>(s1_rev, s2, len1, len2, h, v);
#else
    seaweed_comb_scalar<T>(s1_rev, s2, len1, len2, h, v);
#endif
}

/* ------------------------------------------------------------------------------------------------------
 * 4. Input preparation
 * ------------------------------------------------------------------------------------------------------ */

/* All the memory of one call. It is a single allocation: with the default allocator several large
 * buffers are handed back to the system and faulted in again on every call, which costs more than the
 * combing for small inputs. The storage is zero-initialized, which the padding relies on.
 *
 *   s1_rev    s1 as ids, reversed                      len1 (+ padding)
 *   s2        s2 as ids, readable before and after     len2 (+ s2 padding on both sides)
 *   h, v      the strands leaving the grid             len1 / len2 (+ padding)
 *   prefix, window, suffix   the LCS tables of SeaweedLcs
 *
 * s2 is not needed anymore once the strands are combed, so SeaweedLcs builds its end columns there. */
template <typename T>
class SeaweedWorkspace {
public:
    T* s1_rev;
    T* s2;
    T* h;
    T* v;
    T* prefix; /* len1 + 1 */
    T* window; /* len2 - len1 + 1 */
    T* suffix; /* len1 - 1 */

    SeaweedWorkspace(size_t len1, size_t len2)
    {
        constexpr size_t pad = SeaweedTraits<T>::padding();
        constexpr size_t s2_pad = SeaweedTraits<T>::s2_padding();

        const size_t s1_rev_size = len1 + pad;
        const size_t s2_size = s2_pad + len2 + s2_pad;
        const size_t h_size = len1 + pad;
        const size_t v_size = len2 + pad;
        const size_t prefix_size = len1 + 1;
        const size_t window_size = len2 - len1 + 1;
        const size_t suffix_size = len1 - 1;

        m_storage.resize(s1_rev_size + s2_size + h_size + v_size + prefix_size + window_size + suffix_size);
        T* next = m_storage.data();
        auto take = [&next](size_t size) {
            T* p = next;
            next += size;
            return p;
        };
        s1_rev = take(s1_rev_size);
        s2 = take(s2_size) + s2_pad;
        h = take(h_size);
        v = take(v_size);
        prefix = take(prefix_size);
        window = take(window_size);
        suffix = take(suffix_size);
    }

    /* the pointers point into m_storage */
    SeaweedWorkspace(const SeaweedWorkspace&) = delete;
    SeaweedWorkspace& operator=(const SeaweedWorkspace&) = delete;

private:
    std::vector<T> m_storage;
};

/* Maps the characters to ids of type T, so that two characters are equal exactly when their ids are equal
 * (equality as the pattern match vector defines it, which compares the characters as uint64_t).
 * s1 is stored reversed. s1_rev and s2_ids have to have room for len1 / len2 ids. */
template <typename T, typename InputIt1, typename InputIt2>
void seaweed_char_ids(const Range<InputIt1>& s1, const Range<InputIt2>& s2, T* s1_rev, T* s2_ids)
{
    using CharT1 = iter_value_t<InputIt1>;
    using CharT2 = iter_value_t<InputIt2>;
    const size_t len1 = s1.size();

    /* for characters of the same signedness that fit into T, the (sign extended) value is the id */
    constexpr bool direct = sizeof(CharT1) <= sizeof(T) && sizeof(CharT2) <= sizeof(T) &&
                            std::is_signed<CharT1>::value == std::is_signed<CharT2>::value;
    if (direct) {
        size_t i = len1;
        for (auto ch : s1)
            s1_rev[--i] = static_cast<T>(ch);
        i = 0;
        for (auto ch : s2)
            s2_ids[i++] = static_cast<T>(ch);
        return;
    }

    /* otherwise number the distinct characters of s1. Characters of s2 that do not occur in s1 never match
     * anything, so they get an id that no character of s1 has (ids of s1 are < len1 <= max / 2) */
    std::vector<uint64_t> keys;
    keys.reserve(len1);
    for (auto ch : s1)
        keys.push_back(static_cast<uint64_t>(ch));
    std::sort(keys.begin(), keys.end());
    keys.erase(std::unique(keys.begin(), keys.end()), keys.end());

    auto id_of = [&](uint64_t key) {
        auto it = std::lower_bound(keys.begin(), keys.end(), key);
        if (it == keys.end() || *it != key) return static_cast<T>(~T(0));
        return static_cast<T>(it - keys.begin());
    };

    size_t i = len1;
    for (auto ch : s1)
        s1_rev[--i] = id_of(static_cast<uint64_t>(ch));
    i = 0;
    for (auto ch : s2)
        s2_ids[i++] = id_of(static_cast<uint64_t>(ch));
}

/* ------------------------------------------------------------------------------------------------------
 * 5. LCS tables
 * ------------------------------------------------------------------------------------------------------ */

/* LCS of s1 with all prefixes, windows and suffixes of s2: combs the strands and turns them into tables.
 * All values are below len1 + len2, so they fit into the strand type T. The memory of the object is a
 * single SeaweedWorkspace. */
template <typename T>
class SeaweedLcs {
    SeaweedWorkspace<T> m_ws;
    size_t m_len2_minus_len1;

public:
    /* requires 0 < len1 <= len2 and len1 + len2 < SeaweedTraits<T>::max_strands() */
    template <typename InputIt1, typename InputIt2>
    SeaweedLcs(const Range<InputIt1>& s1, const Range<InputIt2>& s2)
        : m_ws(s1.size(), s2.size()), m_len2_minus_len1(s2.size() - s1.size())
    {
        const size_t len1 = s1.size();
        const size_t len2 = s2.size();

        seaweed_char_ids(s1, s2, m_ws.s1_rev, m_ws.s2);
        seaweed_comb<T>(m_ws.s1_rev, m_ws.s2, len1, len2, m_ws.h, m_ws.v);

        /* s2 is not needed anymore, so the end columns are built in its memory */
        const Strands strands(m_ws.v, m_ws.s2, len1, len2);

        size_t inside = 0;
        build_prefix(m_ws.prefix, strands, inside);
        m_ws.window[0] = m_ws.prefix[len1];
        slide_window(m_ws.window, strands, inside);
        build_suffix(m_ws.suffix, m_len2_minus_len1 + 1, strands, inside);
    }

    /* LCS of s1 and s2[0:k], k = 1..len1 */
    size_t prefix_lcs(size_t k) const
    {
        return static_cast<size_t>(m_ws.prefix[k]);
    }

    /* LCS of s1 and s2[i:i+len1], i = 0..len2-len1 */
    size_t window_lcs(size_t i) const
    {
        return static_cast<size_t>(m_ws.window[i]);
    }

    /* LCS of s1 and s2[i:], i = len2-len1..len2-1 */
    size_t suffix_lcs(size_t i) const
    {
        /* the first suffix is the last window */
        return static_cast<size_t>((i == m_len2_minus_len1) ? m_ws.window[i]
                                                            : m_ws.suffix[i - m_len2_minus_len1 - 1]);
    }

    /* the pointers point into m_ws */
    SeaweedLcs(const SeaweedLcs&) = delete;
    SeaweedLcs& operator=(const SeaweedLcs&) = delete;

private:
    /* the top->bottom strands of the combed grid */
    struct Strands {
        const T* v;
        T* end_col;
        size_t len1;
        size_t len2;

        /* end_col[s]: bottom column where the strand starting at top column s ends, the maximum of T
         * (which is never a column) if it leaves through the right side */
        Strands(const T* v_, T* end_col_, size_t len1_, size_t len2_)
            : v(v_), end_col(end_col_), len1(len1_), len2(len2_)
        {
            std::fill(end_col, end_col + len2, std::numeric_limits<T>::max());
            for (size_t t = 0; t < len2; ++t) {
                size_t strand = static_cast<size_t>(v[t]);
                if (strand >= len1) end_col[strand - len1] = static_cast<T>(t);
            }
        }

        /* the top column where the strand ending at bottom column t started, which wraps around to a
         * huge number if it entered from the left */
        size_t start_col(size_t t) const
        {
            return static_cast<size_t>(v[t]) - len1;
        }

        static size_t in_range(size_t x, size_t first, size_t last)
        {
            return static_cast<size_t>((x - first) < (last - first));
        }

        /* number of top->bottom strands that start or end at column k and start and end in the columns
         * [first, last). A strand that starts and ends at k is only counted once. */
        size_t at_column(size_t k, size_t first, size_t last) const
        {
            const size_t end = static_cast<size_t>(end_col[k]);
            return in_range(end, first, last) + in_range(start_col(k), first, last) - (end == k);
        }
    };

    /* number of top->bottom strands that start and end in the columns [0, k] */
    static void build_prefix(T* prefix_out, const Strands& strands, size_t& inside)
    {
        for (size_t k = 0; k < strands.len1; ++k) {
            inside += strands.at_column(k, 0, k + 1);
            prefix_out[k + 1] = static_cast<T>(k + 1 - inside);
        }
    }

    /* moves the window of length len1 over s2 */
    static void slide_window(T* window_out, const Strands& strands, size_t& inside)
    {
        const size_t len1 = strands.len1;
        for (size_t i = 0; i + len1 < strands.len2; ++i) {
            size_t j = i + len1;
            inside -= strands.at_column(i, i, j);
            inside += strands.at_column(j, i + 1, j + 1);
            window_out[i + 1] = static_cast<T>(len1 - inside);
        }
    }

    /* shrinks the last window to the suffixes */
    static void build_suffix(T* suffix_out, size_t first, const Strands& strands, size_t& inside)
    {
        const size_t len2 = strands.len2;
        for (size_t k = len2 - strands.len1; k + 1 < len2; ++k) {
            inside -= strands.at_column(k, k, len2);
            suffix_out[k + 1 - first] = static_cast<T>(len2 - k - 1 - inside);
        }
    }
};

} // namespace detail
} // namespace rapidfuzz

#include <limits>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iterator>
#include <sys/types.h>
#include <vector>

namespace rapidfuzz {
namespace fuzz {

/**********************************************
 *                  ratio
 *********************************************/

template <typename InputIt1, typename InputIt2>
double ratio(InputIt1 first1, InputIt1 last1, InputIt2 first2, InputIt2 last2, double score_cutoff)
{
    return ratio(detail::make_range(first1, last1), detail::make_range(first2, last2), score_cutoff);
}

template <typename Sentence1, typename Sentence2>
double ratio(const Sentence1& s1, const Sentence2& s2, const double score_cutoff)
{
    double sim = indel_normalized_similarity(s1, s2, detail::cutoff_percent_to_norm_sim(score_cutoff));
    return fuzz_detail::ratio_from_norm_sim(sim, score_cutoff);
}

template <typename CharT1>
template <typename InputIt2>
double CachedRatio<CharT1>::similarity(InputIt2 first2, InputIt2 last2, double score_cutoff,
                                       double score_hint) const
{
    return similarity(detail::make_range(first2, last2), score_cutoff, score_hint);
}

template <typename CharT1>
template <typename Sentence2>
double CachedRatio<CharT1>::similarity(const Sentence2& s2, double score_cutoff, double score_hint) const
{
    double sim = cached_indel.normalized_similarity(s2, detail::cutoff_percent_to_norm_sim(score_cutoff),
                                                    detail::cutoff_percent_to_norm_sim(score_hint));
    return fuzz_detail::ratio_from_norm_sim(sim, score_cutoff);
}

/**********************************************
 *              partial_ratio
 *********************************************/

namespace fuzz_detail {

static RAPIDFUZZ_CONSTEXPR_CXX14 double norm_distance(size_t dist, size_t lensum, double score_cutoff = 0)
{
    double score =
        (lensum > 0) ? (100.0 - 100.0 * static_cast<double>(dist) / static_cast<double>(lensum)) : 100.0;

    return (score >= score_cutoff) ? score : 0;
}

static inline size_t score_cutoff_to_distance(double score_cutoff, size_t lensum)
{
    return rapidfuzz::detail::cutoff_percent_to_dist(lensum, score_cutoff);
}

/* uint64_t -> size_t. A template, so -Wuseless-cast does not complain on platforms where they are the same */
template <typename T>
static inline size_t narrow_to_size(T value)
{
    return static_cast<size_t>(value);
}

/*
 * Visits the candidates of partial_ratio in a fixed order and returns the best alignment. The
 * similarity of a candidate is delegated to a provider, so the order (and therefore the chosen
 * alignment on ties) is identical no matter how the similarities are calculated:
 *   provider.window_distance(i)         indel distance of s2[i:i+len1] to s1
 *   provider.prefix_distance(i, max)    indel distance of s2[0:i] to s1 (any value > max if it is above max)
 *   provider.suffix_distance(i, max)    indel distance of s2[i:] to s1  (any value > max if it is above max)
 * Candidates are compared as the fractions dist / lensum with integer arithmetic only, so the result does
 * not depend on the floating point precision of the platform. The ratio is only
 * calculated once for the best candidate.
 */
template <typename Provider>
ScoreAlignment<double> partial_ratio_search(size_t len1, size_t len2, Provider& provider, double score_cutoff)
{
    ScoreAlignment<double> res;
    res.src_start = 0;
    res.src_end = len1;
    res.dest_start = 0;
    res.dest_end = len1;

    /* best candidate so far as the fraction best_dist / best_len. best_len == 0 means none was found */
    size_t best_dist = 0;
    size_t best_len = 0;

    if (len2 > len1) {
        /* cutoff_dist is exclusive: only a window with a smaller distance is an improvement */
        size_t cutoff_dist = rapidfuzz::detail::cutoff_percent_to_dist(len1 * 2, score_cutoff) + 1;
        constexpr size_t unknown = std::numeric_limits<size_t>::max();

        /* A range of windows [first, second] with the distances of its end points, once they are known.
         * The distances are passed down to the sub ranges instead of being kept in an array with one entry
         * per window, since that array alone costs more than the whole search in typical cases. A range is
         * only split into a left and a right range at once, so a left range hands the distance of its
         * center (its second window) to the range that follows it. */
        struct WindowRange {
            size_t first;
            size_t second;
            size_t first_dist;
            size_t second_dist;
        };
        std::vector<WindowRange> windows;
        std::vector<WindowRange> new_windows;
        /* a level of the search rarely has more than about a thousand ranges (1180 at most for a haystack of
         * 12800 random characters). Reserving them at once avoids a series of growing reallocations. */
        windows.reserve(std::min<size_t>(len2 - len1, 1024));
        new_windows.reserve(std::min<size_t>(len2 - len1, 1024));
        windows.push_back({0, len2 - len1 - 1, unknown, unknown});

        while (!windows.empty()) {
            for (size_t k = 0; k < windows.size(); ++k) {
                WindowRange window = windows[k];
                if (window.first_dist == unknown) {
                    window.first_dist = provider.window_distance(window.first);
                    if (window.first_dist < cutoff_dist) {
                        cutoff_dist = best_dist = window.first_dist;
                        best_len = len1 * 2;
                        res.dest_start = window.first;
                        res.dest_end = window.first + len1;
                        if (best_dist == 0) {
                            res.score = 100;
                            return res;
                        }
                    }
                }
                if (window.second_dist == unknown) {
                    window.second_dist = provider.window_distance(window.second);
                    if (window.second_dist < cutoff_dist) {
                        cutoff_dist = best_dist = window.second_dist;
                        best_len = len1 * 2;
                        res.dest_start = window.second;
                        res.dest_end = window.second + len1;
                        if (best_dist == 0) {
                            res.score = 100;
                            return res;
                        }
                    }
                    /* the center of a split range is the second window of the left and the first of the right
                     * range. Only the initial range has no right neighbor, but it is not split from one. */
                    if (k % 2 == 0 && k + 1 < windows.size() && windows[k + 1].first == window.second)
                        windows[k + 1].first_dist = window.second_dist;
                }

                size_t cell_diff = window.second - window.first;
                if (cell_diff == 1) continue;

                /* find the minimum score possible in the range first <-> last */
                size_t known_edits = detail::abs_diff(window.first_dist, window.second_dist);
                /* half of the cells that are not needed for known_edits can lead to a better score */
                size_t max_score_improvement = (cell_diff - known_edits / 2) / 2 * 2;
                ptrdiff_t min_score =
                    static_cast<ptrdiff_t>(std::min(window.first_dist, window.second_dist)) -
                    static_cast<ptrdiff_t>(max_score_improvement);
                if (min_score < static_cast<ptrdiff_t>(cutoff_dist)) {
                    size_t center = cell_diff / 2;
                    new_windows.push_back({window.first, window.first + center, window.first_dist, unknown});
                    new_windows.push_back(
                        {window.first + center, window.second, unknown, window.second_dist});
                }
            }

            std::swap(windows, new_windows);
            new_windows.clear();
        }
    }

    /* largest distance a candidate with the given lensum may have to be an improvement */
    auto max_dist_for = [&](size_t lensum) -> size_t {
        if (best_len == 0) {
            /* a score of 0 is not an improvement */
            return std::min(rapidfuzz::detail::cutoff_percent_to_dist(lensum, score_cutoff), lensum - 1);
        }
        /* dist / lensum < best_dist / best_len  <=>  dist * best_len < best_dist * lensum */
        /* 64 bit, since the product overflows a 32 bit size_t for long strings */
        return narrow_to_size((static_cast<uint64_t>(best_dist) * lensum - 1) / best_len);
    };

    /* iterate from the longest prefix down, so an exact match (len1 == len2) is found immediately.
     * For len2 > len1 the prefix of length len1 was already handled by the window search. */
    size_t prefix_start = (len2 > len1) ? len1 - 1 : len1;
    for (size_t i = prefix_start; i > 0; --i) {
        size_t lensum = len1 + i;
        size_t max_dist = max_dist_for(lensum);
        size_t dist = provider.prefix_distance(i, max_dist);
        if (dist <= max_dist) {
            best_dist = dist;
            best_len = lensum;
            res.dest_start = 0;
            res.dest_end = i;
            if (dist == 0) {
                res.score = 100.0;
                return res;
            }
        }
    }

    /* for len1 == len2 the full string was already checked in the prefix loop */
    size_t suffix_start = (len2 > len1) ? len2 - len1 : 1;
    for (size_t i = suffix_start; i < len2; ++i) {
        size_t lensum = len1 + len2 - i;
        size_t max_dist = max_dist_for(lensum);
        size_t dist = provider.suffix_distance(i, max_dist);
        if (dist <= max_dist) {
            best_dist = dist;
            best_len = lensum;
            res.dest_start = i;
            res.dest_end = len2;
            if (dist == 0) {
                res.score = 100.0;
                return res;
            }
        }
    }

    if (best_len != 0) {
        double score = (1.0 - static_cast<double>(best_dist) / static_cast<double>(best_len)) * 100;
        if (score >= score_cutoff) res.score = score;
    }

    return res;
}

/* calculates every candidate with the bit-parallel Indel implementation */
template <typename InputIt1, typename InputIt2, typename CachedCharT1>
struct DirectPartialRatioProvider {
    const detail::Range<InputIt2>& s2;
    size_t len1;
    const CachedRatio<CachedCharT1>& cached_ratio;
    const detail::CharSet<iter_value_t<InputIt1>>& s1_char_set;

    size_t window_distance(size_t i) const
    {
        auto first = s2.begin() + static_cast<ptrdiff_t>(i);
        return cached_ratio.cached_indel.distance(
            detail::make_range(first, first + static_cast<ptrdiff_t>(len1)));
    }

    size_t prefix_distance(size_t i, size_t max_dist) const
    {
        auto subseq = detail::make_range(s2.begin(), s2.begin() + static_cast<ptrdiff_t>(i));
        if (!s1_char_set.find(subseq.back())) return max_dist + 1;
        return cached_ratio.cached_indel.distance(subseq, max_dist);
    }

    size_t suffix_distance(size_t i, size_t max_dist) const
    {
        auto subseq = detail::make_range(s2.begin() + static_cast<ptrdiff_t>(i), s2.end());
        if (!s1_char_set.find(subseq.front())) return max_dist + 1;
        return cached_ratio.cached_indel.distance(subseq, max_dist);
    }
};

/* looks the candidates up in the semi-local LCS */
template <typename T>
class SeaweedPartialRatioProvider {
public:
    template <typename InputIt1, typename InputIt2>
    SeaweedPartialRatioProvider(const detail::Range<InputIt1>& s1, const detail::Range<InputIt2>& s2)
        : lcs(s1, s2), len1(s1.size()), len2(s2.size())
    {}

    size_t window_distance(size_t i) const
    {
        return 2 * (len1 - lcs.window_lcs(i));
    }

    size_t prefix_distance(size_t i, size_t) const
    {
        return len1 + i - 2 * lcs.prefix_lcs(i);
    }

    size_t suffix_distance(size_t i, size_t) const
    {
        return len1 + len2 - i - 2 * lcs.suffix_lcs(i);
    }

private:
    detail::SeaweedLcs<T> lcs;
    size_t len1;
    size_t len2;
};

/* Seaweed needs O(len1 * len2) time for any input. The bit-parallel search is faster for short needles and
 * for similar text, but on text without a good match it evaluates nearly every window and grows cubically
 * with the needle length.
 *
 * Break even points measured on random text: with SIMD, seaweed wins from about 16-48 characters
 * (depending on the haystack length) and always from 192 characters on. Without SIMD the comb is much
 * slower, so it only wins for long needles in short haystacks. */
static inline bool use_seaweed(size_t len1, size_t len2)
{
#ifdef RAPIDFUZZ_SIMD
    if (len1 >= 192) return true;
    using Traits = detail::SeaweedTraits<detail::SeaweedStrand16>;
    size_t min_len1 = (len2 < 2 * len1) ? 48 : (len2 < 4 * len1) ? 24 : 16;
    size_t max_ratio = (len1 <= Traits::register_rows()) ? 200 : len1 * Traits::lanes() / 16;
    return len1 >= min_len1 && len2 <= len1 * max_ratio;
#else
    return len1 >= 192 && len2 <= len1 * len1 / 128;
#endif
}

template <typename T, typename InputIt1, typename InputIt2>
ScoreAlignment<double> partial_ratio_seaweed_impl(const detail::Range<InputIt1>& s1,
                                                  const detail::Range<InputIt2>& s2, double score_cutoff)
{
    SeaweedPartialRatioProvider<T> provider(s1, s2);
    return partial_ratio_search(s1.size(), s2.size(), provider, score_cutoff);
}

template <typename InputIt1, typename InputIt2>
bool partial_ratio_seaweed(const detail::Range<InputIt1>& s1, const detail::Range<InputIt2>& s2,
                           double score_cutoff, ScoreAlignment<double>& res)
{
    size_t len1 = s1.size();
    size_t len2 = s2.size();

    if (!use_seaweed(len1, len2)) return false;

    /* The strands are numbered 0 .. len1 + len2 - 1. They are stored in 16 bit lanes when they fit, since
     * that doubles the number of cells per vector. */
    uint64_t strands = static_cast<uint64_t>(len1) + static_cast<uint64_t>(len2);
    if (strands < detail::SeaweedTraits<detail::SeaweedStrand16>::max_strands()) {
        res = partial_ratio_seaweed_impl<detail::SeaweedStrand16>(s1, s2, score_cutoff);
        return true;
    }
    if (strands < detail::SeaweedTraits<detail::SeaweedStrand32>::max_strands()) {
        res = partial_ratio_seaweed_impl<detail::SeaweedStrand32>(s1, s2, score_cutoff);
        return true;
    }
    return false;
}

template <typename InputIt1, typename InputIt2, typename CachedCharT1>
ScoreAlignment<double>
partial_ratio_impl(const detail::Range<InputIt1>& s1, const detail::Range<InputIt2>& s2,
                   const CachedRatio<CachedCharT1>& cached_ratio,
                   const detail::CharSet<iter_value_t<InputIt1>>& s1_char_set, double score_cutoff)
{
    ScoreAlignment<double> res;
    if (partial_ratio_seaweed(s1, s2, score_cutoff, res)) return res;

    DirectPartialRatioProvider<InputIt1, InputIt2, CachedCharT1> provider{s2, s1.size(), cached_ratio,
                                                                          s1_char_set};
    return partial_ratio_search(s1.size(), s2.size(), provider, score_cutoff);
}

template <typename InputIt1, typename InputIt2, typename CharT1 = iter_value_t<InputIt1>>
ScoreAlignment<double> partial_ratio_impl(const detail::Range<InputIt1>& s1,
                                          const detail::Range<InputIt2>& s2, double score_cutoff)
{
    ScoreAlignment<double> res;
    if (partial_ratio_seaweed(s1, s2, score_cutoff, res)) return res;

    CachedRatio<CharT1> cached_ratio(s1);

    detail::CharSet<CharT1> s1_char_set;
    for (auto ch : s1)
        s1_char_set.insert(ch);

    return partial_ratio_impl(s1, s2, cached_ratio, s1_char_set, score_cutoff);
}

} // namespace fuzz_detail

template <typename InputIt1, typename InputIt2>
ScoreAlignment<double> partial_ratio_alignment(InputIt1 first1, InputIt1 last1, InputIt2 first2,
                                               InputIt2 last2, double score_cutoff)
{
    size_t len1 = static_cast<size_t>(std::distance(first1, last1));
    size_t len2 = static_cast<size_t>(std::distance(first2, last2));

    if (len1 > len2) {
        ScoreAlignment<double> result = partial_ratio_alignment(first2, last2, first1, last1, score_cutoff);
        std::swap(result.src_start, result.dest_start);
        std::swap(result.src_end, result.dest_end);
        return result;
    }

    if (score_cutoff > 100) return ScoreAlignment<double>(0, 0, len1, 0, len1);

    if (!len1 || !len2)
        return ScoreAlignment<double>(static_cast<double>(len1 == len2) * 100.0, 0, len1, 0, len1);

    auto s1 = detail::make_range(first1, last1);
    auto s2 = detail::make_range(first2, last2);

    auto alignment = fuzz_detail::partial_ratio_impl(s1, s2, score_cutoff);
    if (alignment.score != 100 && s1.size() == s2.size()) {
        score_cutoff = std::max(score_cutoff, alignment.score);
        auto alignment2 = fuzz_detail::partial_ratio_impl(s2, s1, score_cutoff);
        if (alignment2.score > alignment.score) {
            std::swap(alignment2.src_start, alignment2.dest_start);
            std::swap(alignment2.src_end, alignment2.dest_end);
            return alignment2;
        }
    }

    return alignment;
}

template <typename Sentence1, typename Sentence2>
ScoreAlignment<double> partial_ratio_alignment(const Sentence1& s1, const Sentence2& s2, double score_cutoff)
{
    return partial_ratio_alignment(detail::to_begin(s1), detail::to_end(s1), detail::to_begin(s2),
                                   detail::to_end(s2), score_cutoff);
}

template <typename InputIt1, typename InputIt2>
double partial_ratio(InputIt1 first1, InputIt1 last1, InputIt2 first2, InputIt2 last2, double score_cutoff)
{
    return partial_ratio_alignment(first1, last1, first2, last2, score_cutoff).score;
}

template <typename Sentence1, typename Sentence2>
double partial_ratio(const Sentence1& s1, const Sentence2& s2, double score_cutoff)
{
    return partial_ratio_alignment(s1, s2, score_cutoff).score;
}

template <typename CharT1>
template <typename InputIt1>
CachedPartialRatio<CharT1>::CachedPartialRatio(InputIt1 first1, InputIt1 last1)
    : s1(first1, last1), cached_ratio(first1, last1)
{
    for (const auto& ch : s1)
        s1_char_set.insert(ch);
}

template <typename CharT1>
template <typename InputIt2>
double CachedPartialRatio<CharT1>::similarity(InputIt2 first2, InputIt2 last2, double score_cutoff,
                                              double) const
{
    size_t len1 = s1.size();
    size_t len2 = static_cast<size_t>(std::distance(first2, last2));

    if (len1 > len2)
        return partial_ratio(detail::to_begin(s1), detail::to_end(s1), first2, last2, score_cutoff);

    if (score_cutoff > 100) return 0;

    if (!len1 || !len2) return static_cast<double>(len1 == len2) * 100.0;

    auto s1_ = detail::make_range(s1);
    auto s2 = detail::make_range(first2, last2);

    double score = fuzz_detail::partial_ratio_impl(s1_, s2, cached_ratio, s1_char_set, score_cutoff).score;
    if (score != 100 && s1_.size() == s2.size()) {
        score_cutoff = std::max(score_cutoff, score);
        double score2 = fuzz_detail::partial_ratio_impl(s2, s1_, score_cutoff).score;
        if (score2 > score) return score2;
    }

    return score;
}

template <typename CharT1>
template <typename Sentence2>
double CachedPartialRatio<CharT1>::similarity(const Sentence2& s2, double score_cutoff, double) const
{
    return similarity(detail::to_begin(s2), detail::to_end(s2), score_cutoff);
}

/**********************************************
 *             token_sort_ratio
 *********************************************/
template <typename InputIt1, typename InputIt2>
double token_sort_ratio(InputIt1 first1, InputIt1 last1, InputIt2 first2, InputIt2 last2, double score_cutoff)
{
    if (score_cutoff > 100) return 0;

    return ratio(detail::sorted_split(first1, last1).join(), detail::sorted_split(first2, last2).join(),
                 score_cutoff);
}

template <typename Sentence1, typename Sentence2>
double token_sort_ratio(const Sentence1& s1, const Sentence2& s2, double score_cutoff)
{
    return token_sort_ratio(detail::to_begin(s1), detail::to_end(s1), detail::to_begin(s2),
                            detail::to_end(s2), score_cutoff);
}

template <typename CharT1>
template <typename InputIt2>
double CachedTokenSortRatio<CharT1>::similarity(InputIt2 first2, InputIt2 last2, double score_cutoff,
                                                double) const
{
    if (score_cutoff > 100) return 0;

    return cached_ratio.similarity(detail::sorted_split(first2, last2).join(), score_cutoff);
}

template <typename CharT1>
template <typename Sentence2>
double CachedTokenSortRatio<CharT1>::similarity(const Sentence2& s2, double score_cutoff, double) const
{
    return similarity(detail::to_begin(s2), detail::to_end(s2), score_cutoff);
}

/**********************************************
 *          partial_token_sort_ratio
 *********************************************/

template <typename InputIt1, typename InputIt2>
double partial_token_sort_ratio(InputIt1 first1, InputIt1 last1, InputIt2 first2, InputIt2 last2,
                                double score_cutoff)
{
    if (score_cutoff > 100) return 0;

    return partial_ratio(detail::sorted_split(first1, last1).join(),
                         detail::sorted_split(first2, last2).join(), score_cutoff);
}

template <typename Sentence1, typename Sentence2>
double partial_token_sort_ratio(const Sentence1& s1, const Sentence2& s2, double score_cutoff)
{
    return partial_token_sort_ratio(detail::to_begin(s1), detail::to_end(s1), detail::to_begin(s2),
                                    detail::to_end(s2), score_cutoff);
}

template <typename CharT1>
template <typename InputIt2>
double CachedPartialTokenSortRatio<CharT1>::similarity(InputIt2 first2, InputIt2 last2, double score_cutoff,
                                                       double) const
{
    if (score_cutoff > 100) return 0;

    return cached_partial_ratio.similarity(detail::sorted_split(first2, last2).join(), score_cutoff);
}

template <typename CharT1>
template <typename Sentence2>
double CachedPartialTokenSortRatio<CharT1>::similarity(const Sentence2& s2, double score_cutoff, double) const
{
    return similarity(detail::to_begin(s2), detail::to_end(s2), score_cutoff);
}

/**********************************************
 *               token_set_ratio
 *********************************************/

namespace fuzz_detail {
template <typename InputIt1, typename InputIt2>
double token_set_ratio(const rapidfuzz::detail::SplittedSentenceView<InputIt1>& tokens_a,
                       const rapidfuzz::detail::SplittedSentenceView<InputIt2>& tokens_b,
                       const double score_cutoff)
{
    /* in FuzzyWuzzy this returns 0. For sake of compatibility return 0 here as well
     * see https://github.com/rapidfuzz/RapidFuzz/issues/110 */
    if (tokens_a.empty() || tokens_b.empty()) return 0;

    auto decomposition = detail::set_decomposition(tokens_a, tokens_b);
    auto intersect = decomposition.intersection;
    auto diff_ab = decomposition.difference_ab;
    auto diff_ba = decomposition.difference_ba;

    // one sentence is part of the other one
    if (!intersect.empty() && (diff_ab.empty() || diff_ba.empty())) return 100;

    auto diff_ab_joined = diff_ab.join();
    auto diff_ba_joined = diff_ba.join();

    size_t ab_len = diff_ab_joined.size();
    size_t ba_len = diff_ba_joined.size();
    size_t sect_len = intersect.length();

    // string length sect+ab <-> sect and sect+ba <-> sect
    size_t sect_ab_len = sect_len + bool(sect_len) + ab_len;
    size_t sect_ba_len = sect_len + bool(sect_len) + ba_len;

    double result = 0;
    size_t cutoff_distance = score_cutoff_to_distance(score_cutoff, sect_ab_len + sect_ba_len);
    size_t dist = indel_distance(diff_ab_joined, diff_ba_joined, cutoff_distance);

    if (dist <= cutoff_distance) result = norm_distance(dist, sect_ab_len + sect_ba_len, score_cutoff);

    // exit early since the other ratios are 0
    if (!sect_len) return result;

    // levenshtein distance sect+ab <-> sect and sect+ba <-> sect
    // since only sect is similar in them the distance can be calculated based on
    // the length difference
    size_t sect_ab_dist = bool(sect_len) + ab_len;
    double sect_ab_ratio = norm_distance(sect_ab_dist, sect_len + sect_ab_len, score_cutoff);

    size_t sect_ba_dist = bool(sect_len) + ba_len;
    double sect_ba_ratio = norm_distance(sect_ba_dist, sect_len + sect_ba_len, score_cutoff);

    return std::max({result, sect_ab_ratio, sect_ba_ratio});
}
} // namespace fuzz_detail

template <typename InputIt1, typename InputIt2>
double token_set_ratio(InputIt1 first1, InputIt1 last1, InputIt2 first2, InputIt2 last2, double score_cutoff)
{
    if (score_cutoff > 100) return 0;

    return fuzz_detail::token_set_ratio(detail::sorted_split(first1, last1),
                                        detail::sorted_split(first2, last2), score_cutoff);
}

template <typename Sentence1, typename Sentence2>
double token_set_ratio(const Sentence1& s1, const Sentence2& s2, double score_cutoff)
{
    return token_set_ratio(detail::to_begin(s1), detail::to_end(s1), detail::to_begin(s2), detail::to_end(s2),
                           score_cutoff);
}

template <typename CharT1>
template <typename InputIt2>
double CachedTokenSetRatio<CharT1>::similarity(InputIt2 first2, InputIt2 last2, double score_cutoff,
                                               double) const
{
    if (score_cutoff > 100) return 0;

    return fuzz_detail::token_set_ratio(tokens_s1, detail::sorted_split(first2, last2), score_cutoff);
}

template <typename CharT1>
template <typename Sentence2>
double CachedTokenSetRatio<CharT1>::similarity(const Sentence2& s2, double score_cutoff, double) const
{
    return similarity(detail::to_begin(s2), detail::to_end(s2), score_cutoff);
}

/**********************************************
 *          partial_token_set_ratio
 *********************************************/

namespace fuzz_detail {
template <typename InputIt1, typename InputIt2>
double partial_token_set_ratio(const rapidfuzz::detail::SplittedSentenceView<InputIt1>& tokens_a,
                               const rapidfuzz::detail::SplittedSentenceView<InputIt2>& tokens_b,
                               const double score_cutoff)
{
    /* in FuzzyWuzzy this returns 0. For sake of compatibility return 0 here as well
     * see https://github.com/rapidfuzz/RapidFuzz/issues/110 */
    if (tokens_a.empty() || tokens_b.empty()) return 0;

    auto decomposition = detail::set_decomposition(tokens_a, tokens_b);

    // exit early when there is a common word in both sequences
    if (!decomposition.intersection.empty()) return 100;

    return partial_ratio(decomposition.difference_ab.join(), decomposition.difference_ba.join(),
                         score_cutoff);
}
} // namespace fuzz_detail

template <typename InputIt1, typename InputIt2>
double partial_token_set_ratio(InputIt1 first1, InputIt1 last1, InputIt2 first2, InputIt2 last2,
                               double score_cutoff)
{
    if (score_cutoff > 100) return 0;

    return fuzz_detail::partial_token_set_ratio(detail::sorted_split(first1, last1),
                                                detail::sorted_split(first2, last2), score_cutoff);
}

template <typename Sentence1, typename Sentence2>
double partial_token_set_ratio(const Sentence1& s1, const Sentence2& s2, double score_cutoff)
{
    return partial_token_set_ratio(detail::to_begin(s1), detail::to_end(s1), detail::to_begin(s2),
                                   detail::to_end(s2), score_cutoff);
}

template <typename CharT1>
template <typename InputIt2>
double CachedPartialTokenSetRatio<CharT1>::similarity(InputIt2 first2, InputIt2 last2, double score_cutoff,
                                                      double) const
{
    if (score_cutoff > 100) return 0;

    return fuzz_detail::partial_token_set_ratio(tokens_s1, detail::sorted_split(first2, last2), score_cutoff);
}

template <typename CharT1>
template <typename Sentence2>
double CachedPartialTokenSetRatio<CharT1>::similarity(const Sentence2& s2, double score_cutoff, double) const
{
    return similarity(detail::to_begin(s2), detail::to_end(s2), score_cutoff);
}

/**********************************************
 *                token_ratio
 *********************************************/

template <typename InputIt1, typename InputIt2>
double token_ratio(InputIt1 first1, InputIt1 last1, InputIt2 first2, InputIt2 last2, double score_cutoff)
{
    if (score_cutoff > 100) return 0;

    auto tokens_a = detail::sorted_split(first1, last1);
    auto tokens_b = detail::sorted_split(first2, last2);

    auto decomposition = detail::set_decomposition(tokens_a, tokens_b);
    auto intersect = decomposition.intersection;
    auto diff_ab = decomposition.difference_ab;
    auto diff_ba = decomposition.difference_ba;

    if (!intersect.empty() && (diff_ab.empty() || diff_ba.empty())) return 100;

    auto diff_ab_joined = diff_ab.join();
    auto diff_ba_joined = diff_ba.join();

    size_t ab_len = diff_ab_joined.size();
    size_t ba_len = diff_ba_joined.size();
    size_t sect_len = intersect.length();

    double result = ratio(tokens_a.join(), tokens_b.join(), score_cutoff);

    // string length sect+ab <-> sect and sect+ba <-> sect
    size_t sect_ab_len = sect_len + bool(sect_len) + ab_len;
    size_t sect_ba_len = sect_len + bool(sect_len) + ba_len;

    size_t cutoff_distance = fuzz_detail::score_cutoff_to_distance(score_cutoff, sect_ab_len + sect_ba_len);
    size_t dist = indel_distance(diff_ab_joined, diff_ba_joined, cutoff_distance);
    if (dist <= cutoff_distance)
        result = std::max(result, fuzz_detail::norm_distance(dist, sect_ab_len + sect_ba_len, score_cutoff));

    // exit early since the other ratios are 0
    if (!sect_len) return result;

    // levenshtein distance sect+ab <-> sect and sect+ba <-> sect
    // since only sect is similar in them the distance can be calculated based on
    // the length difference
    size_t sect_ab_dist = bool(sect_len) + ab_len;
    double sect_ab_ratio = fuzz_detail::norm_distance(sect_ab_dist, sect_len + sect_ab_len, score_cutoff);

    size_t sect_ba_dist = bool(sect_len) + ba_len;
    double sect_ba_ratio = fuzz_detail::norm_distance(sect_ba_dist, sect_len + sect_ba_len, score_cutoff);

    return std::max({result, sect_ab_ratio, sect_ba_ratio});
}

template <typename Sentence1, typename Sentence2>
double token_ratio(const Sentence1& s1, const Sentence2& s2, double score_cutoff)
{
    return token_ratio(detail::to_begin(s1), detail::to_end(s1), detail::to_begin(s2), detail::to_end(s2),
                       score_cutoff);
}

namespace fuzz_detail {
template <typename CharT1, typename CachedCharT1, typename InputIt2>
double token_ratio(const rapidfuzz::detail::SplittedSentenceView<CharT1>& s1_tokens,
                   const CachedRatio<CachedCharT1>& cached_ratio_s1_sorted, InputIt2 first2, InputIt2 last2,
                   double score_cutoff)
{
    if (score_cutoff > 100) return 0;

    auto s2_tokens = detail::sorted_split(first2, last2);

    auto decomposition = detail::set_decomposition(s1_tokens, s2_tokens);
    auto intersect = decomposition.intersection;
    auto diff_ab = decomposition.difference_ab;
    auto diff_ba = decomposition.difference_ba;

    if (!intersect.empty() && (diff_ab.empty() || diff_ba.empty())) return 100;

    auto diff_ab_joined = diff_ab.join();
    auto diff_ba_joined = diff_ba.join();

    size_t ab_len = diff_ab_joined.size();
    size_t ba_len = diff_ba_joined.size();
    size_t sect_len = intersect.length();

    double result = cached_ratio_s1_sorted.similarity(s2_tokens.join(), score_cutoff);

    // string length sect+ab <-> sect and sect+ba <-> sect
    size_t sect_ab_len = sect_len + bool(sect_len) + ab_len;
    size_t sect_ba_len = sect_len + bool(sect_len) + ba_len;

    size_t cutoff_distance = score_cutoff_to_distance(score_cutoff, sect_ab_len + sect_ba_len);
    size_t dist = indel_distance(diff_ab_joined, diff_ba_joined, cutoff_distance);
    if (dist <= cutoff_distance)
        result = std::max(result, norm_distance(dist, sect_ab_len + sect_ba_len, score_cutoff));

    // exit early since the other ratios are 0
    if (!sect_len) return result;

    // levenshtein distance sect+ab <-> sect and sect+ba <-> sect
    // since only sect is similar in them the distance can be calculated based on
    // the length difference
    size_t sect_ab_dist = bool(sect_len) + ab_len;
    double sect_ab_ratio = norm_distance(sect_ab_dist, sect_len + sect_ab_len, score_cutoff);

    size_t sect_ba_dist = bool(sect_len) + ba_len;
    double sect_ba_ratio = norm_distance(sect_ba_dist, sect_len + sect_ba_len, score_cutoff);

    return std::max({result, sect_ab_ratio, sect_ba_ratio});
}

// todo this is a temporary solution until WRatio is properly implemented using other scorers
template <typename CharT1, typename InputIt1, typename InputIt2>
double token_ratio(const std::vector<CharT1>& s1_sorted,
                   const rapidfuzz::detail::SplittedSentenceView<InputIt1>& tokens_s1,
                   const detail::BlockPatternMatchVector& blockmap_s1_sorted, InputIt2 first2, InputIt2 last2,
                   double score_cutoff)
{
    if (score_cutoff > 100) return 0;

    auto tokens_b = detail::sorted_split(first2, last2);

    auto decomposition = detail::set_decomposition(tokens_s1, tokens_b);
    auto intersect = decomposition.intersection;
    auto diff_ab = decomposition.difference_ab;
    auto diff_ba = decomposition.difference_ba;

    if (!intersect.empty() && (diff_ab.empty() || diff_ba.empty())) return 100;

    auto diff_ab_joined = diff_ab.join();
    auto diff_ba_joined = diff_ba.join();

    size_t ab_len = diff_ab_joined.size();
    size_t ba_len = diff_ba_joined.size();
    size_t sect_len = intersect.length();

    double result = 0;
    auto s2_sorted = tokens_b.join();
    if (s1_sorted.size() < 65) {
        double norm_sim = detail::indel_normalized_similarity(
            blockmap_s1_sorted, detail::make_range(s1_sorted), detail::make_range(s2_sorted),
            detail::cutoff_percent_to_norm_sim(score_cutoff));
        result = fuzz_detail::ratio_from_norm_sim(norm_sim, score_cutoff);
    }
    else {
        result = fuzz::ratio(s1_sorted, s2_sorted, score_cutoff);
    }

    // string length sect+ab <-> sect and sect+ba <-> sect
    size_t sect_ab_len = sect_len + bool(sect_len) + ab_len;
    size_t sect_ba_len = sect_len + bool(sect_len) + ba_len;

    size_t cutoff_distance = score_cutoff_to_distance(score_cutoff, sect_ab_len + sect_ba_len);
    size_t dist = indel_distance(diff_ab_joined, diff_ba_joined, cutoff_distance);
    if (dist <= cutoff_distance)
        result = std::max(result, norm_distance(dist, sect_ab_len + sect_ba_len, score_cutoff));

    // exit early since the other ratios are 0
    if (!sect_len) return result;

    // levenshtein distance sect+ab <-> sect and sect+ba <-> sect
    // since only sect is similar in them the distance can be calculated based on
    // the length difference
    size_t sect_ab_dist = bool(sect_len) + ab_len;
    double sect_ab_ratio = norm_distance(sect_ab_dist, sect_len + sect_ab_len, score_cutoff);

    size_t sect_ba_dist = bool(sect_len) + ba_len;
    double sect_ba_ratio = norm_distance(sect_ba_dist, sect_len + sect_ba_len, score_cutoff);

    return std::max({result, sect_ab_ratio, sect_ba_ratio});
}
} // namespace fuzz_detail

template <typename CharT1>
template <typename InputIt2>
double CachedTokenRatio<CharT1>::similarity(InputIt2 first2, InputIt2 last2, double score_cutoff,
                                            double) const
{
    return fuzz_detail::token_ratio(s1_tokens, cached_ratio_s1_sorted, first2, last2, score_cutoff);
}

template <typename CharT1>
template <typename Sentence2>
double CachedTokenRatio<CharT1>::similarity(const Sentence2& s2, double score_cutoff, double) const
{
    return similarity(detail::to_begin(s2), detail::to_end(s2), score_cutoff);
}

/**********************************************
 *            partial_token_ratio
 *********************************************/

template <typename InputIt1, typename InputIt2>
double partial_token_ratio(InputIt1 first1, InputIt1 last1, InputIt2 first2, InputIt2 last2,
                           double score_cutoff)
{
    if (score_cutoff > 100) return 0;

    auto tokens_a = detail::sorted_split(first1, last1);
    auto tokens_b = detail::sorted_split(first2, last2);

    auto decomposition = detail::set_decomposition(tokens_a, tokens_b);

    // exit early when there is a common word in both sequences
    if (!decomposition.intersection.empty()) return 100;

    auto diff_ab = decomposition.difference_ab;
    auto diff_ba = decomposition.difference_ba;

    double result = partial_ratio(tokens_a.join(), tokens_b.join(), score_cutoff);

    // do not calculate the same partial_ratio twice
    if (tokens_a.word_count() == diff_ab.word_count() && tokens_b.word_count() == diff_ba.word_count()) {
        return result;
    }

    score_cutoff = std::max(score_cutoff, result);
    return std::max(result, partial_ratio(diff_ab.join(), diff_ba.join(), score_cutoff));
}

template <typename Sentence1, typename Sentence2>
double partial_token_ratio(const Sentence1& s1, const Sentence2& s2, double score_cutoff)
{
    return partial_token_ratio(detail::to_begin(s1), detail::to_end(s1), detail::to_begin(s2),
                               detail::to_end(s2), score_cutoff);
}

namespace fuzz_detail {
template <typename CharT1, typename InputIt1, typename InputIt2>
double partial_token_ratio(const std::vector<CharT1>& s1_sorted,
                           const rapidfuzz::detail::SplittedSentenceView<InputIt1>& tokens_s1,
                           InputIt2 first2, InputIt2 last2, double score_cutoff)
{
    if (score_cutoff > 100) return 0;

    auto tokens_b = detail::sorted_split(first2, last2);

    auto decomposition = detail::set_decomposition(tokens_s1, tokens_b);

    // exit early when there is a common word in both sequences
    if (!decomposition.intersection.empty()) return 100;

    auto diff_ab = decomposition.difference_ab;
    auto diff_ba = decomposition.difference_ba;

    double result = partial_ratio(s1_sorted, tokens_b.join(), score_cutoff);

    // do not calculate the same partial_ratio twice
    if (tokens_s1.word_count() == diff_ab.word_count() && tokens_b.word_count() == diff_ba.word_count()) {
        return result;
    }

    score_cutoff = std::max(score_cutoff, result);
    return std::max(result, partial_ratio(diff_ab.join(), diff_ba.join(), score_cutoff));
}

} // namespace fuzz_detail

template <typename CharT1>
template <typename InputIt2>
double CachedPartialTokenRatio<CharT1>::similarity(InputIt2 first2, InputIt2 last2, double score_cutoff,
                                                   double) const
{
    return fuzz_detail::partial_token_ratio(s1_sorted, tokens_s1, first2, last2, score_cutoff);
}

template <typename CharT1>
template <typename Sentence2>
double CachedPartialTokenRatio<CharT1>::similarity(const Sentence2& s2, double score_cutoff, double) const
{
    return similarity(detail::to_begin(s2), detail::to_end(s2), score_cutoff);
}

/**********************************************
 *                  WRatio
 *********************************************/

template <typename InputIt1, typename InputIt2>
double WRatio(InputIt1 first1, InputIt1 last1, InputIt2 first2, InputIt2 last2, double score_cutoff)
{
    if (score_cutoff > 100) return 0;

    constexpr double UNBASE_SCALE = 0.95;

    auto len1 = std::distance(first1, last1);
    auto len2 = std::distance(first2, last2);

    /* in FuzzyWuzzy this returns 0. For sake of compatibility return 0 here as well
     * see https://github.com/rapidfuzz/RapidFuzz/issues/110 */
    if (!len1 || !len2) return 0;

    double len_ratio = (len1 > len2) ? static_cast<double>(len1) / static_cast<double>(len2)
                                     : static_cast<double>(len2) / static_cast<double>(len1);

    double end_ratio = ratio(first1, last1, first2, last2, score_cutoff);

    const double final_cutoff = score_cutoff;

    if (len_ratio < 1.5) {
        score_cutoff = detail::cutoff_unscale(std::max(score_cutoff, end_ratio), UNBASE_SCALE);
        double r = token_ratio(first1, last1, first2, last2, score_cutoff) * UNBASE_SCALE;
        return std::max(end_ratio, (r >= final_cutoff) ? r : 0.0);
    }

    const double PARTIAL_SCALE = (len_ratio <= 8.0) ? 0.9 : 0.6;

    score_cutoff = detail::cutoff_unscale(std::max(score_cutoff, end_ratio), PARTIAL_SCALE);
    double partial = partial_ratio(first1, last1, first2, last2, score_cutoff) * PARTIAL_SCALE;
    end_ratio = std::max(end_ratio, (partial >= final_cutoff) ? partial : 0.0);

    score_cutoff = detail::cutoff_unscale(std::max(score_cutoff, end_ratio), UNBASE_SCALE);
    double r = partial_token_ratio(first1, last1, first2, last2, score_cutoff) * UNBASE_SCALE * PARTIAL_SCALE;
    return std::max(end_ratio, (r >= final_cutoff) ? r : 0.0);
}

template <typename Sentence1, typename Sentence2>
double WRatio(const Sentence1& s1, const Sentence2& s2, double score_cutoff)
{
    return WRatio(detail::to_begin(s1), detail::to_end(s1), detail::to_begin(s2), detail::to_end(s2),
                  score_cutoff);
}

template <typename Sentence1>
template <typename InputIt1>
CachedWRatio<Sentence1>::CachedWRatio(InputIt1 first1, InputIt1 last1)
    : s1(first1, last1),
      cached_partial_ratio(first1, last1),
      tokens_s1(detail::sorted_split(s1.data(), s1.data() + s1.size())),
      s1_sorted(tokens_s1.join()),
      blockmap_s1_sorted(detail::make_range(s1_sorted))
{}

template <typename CharT1>
template <typename InputIt2>
double CachedWRatio<CharT1>::similarity(InputIt2 first2, InputIt2 last2, double score_cutoff, double) const
{
    if (score_cutoff > 100) return 0;

    constexpr double UNBASE_SCALE = 0.95;

    size_t len1 = s1.size();
    size_t len2 = static_cast<size_t>(std::distance(first2, last2));

    /* in FuzzyWuzzy this returns 0. For sake of compatibility return 0 here as well
     * see https://github.com/rapidfuzz/RapidFuzz/issues/110 */
    if (!len1 || !len2) return 0;

    double len_ratio = (len1 > len2) ? static_cast<double>(len1) / static_cast<double>(len2)
                                     : static_cast<double>(len2) / static_cast<double>(len1);

    double end_ratio = cached_partial_ratio.cached_ratio.similarity(first2, last2, score_cutoff);

    const double final_cutoff = score_cutoff;

    if (len_ratio < 1.5) {
        score_cutoff = detail::cutoff_unscale(std::max(score_cutoff, end_ratio), UNBASE_SCALE);
        // use pre calculated values
        double r =
            fuzz_detail::token_ratio(s1_sorted, tokens_s1, blockmap_s1_sorted, first2, last2, score_cutoff) *
            UNBASE_SCALE;
        return std::max(end_ratio, (r >= final_cutoff) ? r : 0.0);
    }

    const double PARTIAL_SCALE = (len_ratio <= 8.0) ? 0.9 : 0.6;

    score_cutoff = detail::cutoff_unscale(std::max(score_cutoff, end_ratio), PARTIAL_SCALE);
    double partial = cached_partial_ratio.similarity(first2, last2, score_cutoff) * PARTIAL_SCALE;
    end_ratio = std::max(end_ratio, (partial >= final_cutoff) ? partial : 0.0);

    score_cutoff = detail::cutoff_unscale(std::max(score_cutoff, end_ratio), UNBASE_SCALE);
    double r = fuzz_detail::partial_token_ratio(s1_sorted, tokens_s1, first2, last2, score_cutoff) *
               UNBASE_SCALE * PARTIAL_SCALE;
    return std::max(end_ratio, (r >= final_cutoff) ? r : 0.0);
}

template <typename CharT1>
template <typename Sentence2>
double CachedWRatio<CharT1>::similarity(const Sentence2& s2, double score_cutoff, double) const
{
    return similarity(detail::to_begin(s2), detail::to_end(s2), score_cutoff);
}

/**********************************************
 *                QRatio
 *********************************************/

template <typename InputIt1, typename InputIt2>
double QRatio(InputIt1 first1, InputIt1 last1, InputIt2 first2, InputIt2 last2, double score_cutoff)
{
    ptrdiff_t len1 = std::distance(first1, last1);
    ptrdiff_t len2 = std::distance(first2, last2);

    /* in FuzzyWuzzy this returns 0. For sake of compatibility return 0 here as well
     * see https://github.com/rapidfuzz/RapidFuzz/issues/110 */
    if (!len1 || !len2) return 0;

    return ratio(first1, last1, first2, last2, score_cutoff);
}

template <typename Sentence1, typename Sentence2>
double QRatio(const Sentence1& s1, const Sentence2& s2, double score_cutoff)
{
    return QRatio(detail::to_begin(s1), detail::to_end(s1), detail::to_begin(s2), detail::to_end(s2),
                  score_cutoff);
}

template <typename CharT1>
template <typename InputIt2>
double CachedQRatio<CharT1>::similarity(InputIt2 first2, InputIt2 last2, double score_cutoff, double) const
{
    auto len2 = std::distance(first2, last2);

    /* in FuzzyWuzzy this returns 0. For sake of compatibility return 0 here as well
     * see https://github.com/rapidfuzz/RapidFuzz/issues/110 */
    if (s1.empty() || !len2) return 0;

    return cached_ratio.similarity(first2, last2, score_cutoff);
}

template <typename CharT1>
template <typename Sentence2>
double CachedQRatio<CharT1>::similarity(const Sentence2& s2, double score_cutoff, double) const
{
    return similarity(detail::to_begin(s2), detail::to_end(s2), score_cutoff);
}

} // namespace fuzz
} // namespace rapidfuzz

#endif // RAPIDFUZZ_AMALGAMATED_HPP_INCLUDED
