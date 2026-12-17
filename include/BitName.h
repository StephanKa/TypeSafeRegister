#pragma once
#include <string_view>

/** @brief Non-owning display name associated with a register field. */
struct BitName
{
    /** @brief Construct the default name, `Reserved`. */
    constexpr BitName() : name("Reserved")
    {}

    /**
     * @brief Construct a field name from a string view.
     * @param data Non-owning field-name text.
     */
    constexpr explicit BitName(std::string_view data) : name{ data }
    {}

    /** @brief Display name of the field. */
    std::string_view name;
};
