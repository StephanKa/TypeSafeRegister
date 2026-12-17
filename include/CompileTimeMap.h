#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <expected>

/** @brief A key-value pair stored in a compile-time map. */
template<typename Key, typename Value>
struct Element
{
    /** @brief Map lookup key. */
    Key key;
    /** @brief Value associated with the key. */
    Value value;
};

/**
 * @brief Compare map elements by key.
 * @tparam Key Element key type.
 * @tparam Value Element value type.
 * @param lhs First element.
 * @param rhs Second element.
 * @return `true` when both elements have equal keys.
 */
template<typename Key, typename Value>
consteval bool operator==(const Element<Key, Value> &lhs, const Element<Key, Value> &rhs)
{
    return lhs.key == rhs.key;
}

namespace details {

/** @brief Error returned when compile-time map lookup fails. */
enum class CompileTimeMapError : std::uint8_t
{
    /** @brief Lookup key is not present in the map. */
    KeyNotFound,
};

/**
 * @brief Fixed-size compile-time map implementation returned by CompileTimeMap().
 * @tparam Key Type of each key.
 * @tparam Value Type of each mapped value.
 * @tparam Size Number of stored elements.
 */
template<typename Key, typename Value, size_t Size>
class CompileTimeMapImpl
{
  public:
    /**
     * @brief Construct a map from exactly Size key-value elements.
     * @tparam Args Argument types used to initialize the elements.
     * @param elements Elements stored in the map.
     */
    template<typename... Args>
    consteval explicit CompileTimeMapImpl(Args... elements) : data{ std::move(elements)... }
    {}

    /**
     * @brief Check whether all map keys are unique.
     * @return `true` when no key occurs more than once.
     */
    [[nodiscard]] consteval bool allAreUnique() const
    {
        for (auto iter = data.begin(); iter < data.end(); ++iter) {
            if (containsIter(iter + 1, iter->key)) {
                return false;
            }
        }

        return true;
    }
    /**
     * @brief Check whether the map contains a key.
     * @param key Key to find.
     * @return `true` when a matching entry exists.
     */
    consteval bool contains(const Key &key) const
    {
        return std::find_if(data.begin(), data.end(), [&key](const auto &elt) { return elt.key == key; }) != data.end();
    }
    /**
     * @brief Find the value associated with a key.
     * @param key Key to find.
     * @return The associated value, or `KeyNotFound` when no entry matches.
     */
    constexpr std::expected<Value, CompileTimeMapError> getValue(const Key &key) const
    {
        auto iterator = std::ranges::find_if(data, [&key](const auto &elt) { return elt.key == key; });
        if (iterator != data.end()) {
            return iterator->value;
        }
        return std::unexpected(CompileTimeMapError::KeyNotFound);
    }

    /** @brief Return the number of entries. @return Map size. */
    consteval auto getSize() const
    {
        return Size;
    }

    /** @brief Return map keys in insertion order. @return Array of map keys. */
    consteval auto getKeys() const
    {
        std::array<Key, Size> temp;
        std::transform(data.begin(), data.end(), temp.begin(), [](const auto &val) { return val.key; });
        return temp;
    }

    /** @brief Return map values in insertion order. @return Array of mapped values. */
    consteval auto getValues() const
    {
        std::array<Value, Size> temp;
        std::transform(data.begin(), data.end(), temp.begin(), [](const auto &val) { return val.value; });
        return temp;
    }

  private:
    consteval bool containsIter(auto startIter, const Key &key) const
    {
        return std::find_if(startIter, data.end(), [&key](const auto &elt) { return elt.key == key; }) != data.end();
    }
    std::array<Element<Key, Value>, Size> data{};
};
}// namespace details

/**
 * @brief Create a fixed-size compile-time map from key-value elements.
 * @tparam Key Type of each key.
 * @tparam Value Type of each mapped value.
 * @tparam Args Types of the supplied map elements.
 * @param args Elements to store, in lookup iteration order.
 * @return A compile-time map containing the supplied elements.
 */
template<typename Key, typename Value, typename... Args>
consteval auto CompileTimeMap(Args... args)
{
    return details::CompileTimeMapImpl<Key, Value, sizeof...(args)>(args...);
}
