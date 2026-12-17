#pragma once

#include "reflection_examples/text.hpp"

#include <cstdint>
#include <string_view>

namespace reflection_examples::svd::xml {
constexpr std::string_view value(std::string_view block, std::string_view tag)
{
    std::size_t begin{};
    while ((begin = block.find('<', begin)) != std::string_view::npos) {
        if (const auto name_begin = begin + 1; block.substr(name_begin, tag.size()) == tag && name_begin + tag.size() < block.size() && block[name_begin + tag.size()] == '>') {
            break;
        }
        ++begin;
    }
    if (begin == std::string_view::npos) {
        return {};
    }
    const auto value_begin = begin + tag.size() + 2;
    const auto end = block.find(std::string_view{ "</" }, value_begin);
    if (end == std::string_view::npos) {
        return {};
    }
    return trim(block.substr(value_begin, end - value_begin));
}

constexpr std::string_view attribute(std::string_view opening_tag, std::string_view name)
{
    const auto assignment = opening_tag.find(name);
    if (assignment == std::string_view::npos) {
        return {};
    }
    const auto quote = opening_tag.find('"', assignment + name.size());
    if (quote == std::string_view::npos) {
        return {};
    }
    const auto end = opening_tag.find('"', quote + 1);
    return end == std::string_view::npos ? std::string_view{} : opening_tag.substr(quote + 1, end - quote - 1);
}

constexpr std::size_t opening(std::string_view block, std::string_view tag, std::size_t start = 0)
{
    while ((start = block.find('<', start)) != std::string_view::npos) {
        if (const auto after = start + tag.size() + 1; block.substr(start + 1, tag.size()) == tag && after < block.size()
                                                       && (block[after] == '>' || block[after] == ' ' || block[after] == '\t' || block[after] == '\r' || block[after] == '\n')) {
            return start;
        }
        ++start;
    }
    return std::string_view::npos;
}

constexpr std::size_t closing(std::string_view block, std::string_view tag, std::size_t start = 0)
{
    while ((start = block.find("</", start)) != std::string_view::npos) {
        if (const auto after = start + tag.size() + 2; block.substr(start + 2, tag.size()) == tag && after < block.size() && block[after] == '>') {
            return start;
        }
        start += 2;
    }
    return std::string_view::npos;
}

constexpr std::string_view element(std::string_view block, std::string_view tag, std::size_t start = 0)
{
    const auto begin = opening(block, tag, start);
    if (begin == std::string_view::npos) {
        return {};
    }
    auto cursor = block.find('>', begin);
    std::size_t depth = 1;
    while (cursor != std::string_view::npos) {
        const auto next_open = opening(block, tag, cursor + 1);
        const auto next_close = closing(block, tag, cursor + 1);
        if (next_close == std::string_view::npos) {
            return {};
        }
        if (next_open != std::string_view::npos && next_open < next_close) {
            ++depth;
            cursor = next_open;
            continue;
        }
        if (--depth == 0) {
            return block.substr(begin, next_close + tag.size() + 3 - begin);
        }
        cursor = next_close;
    }
    return {};
}

constexpr std::string_view opening_tag(std::string_view element)
{
    const auto end = element.find('>');
    return end == std::string_view::npos ? std::string_view{} : element.substr(0, end + 1);
}

constexpr std::size_t nesting_depth(std::string_view block, std::string_view tag, std::size_t position)
{
    std::size_t depth{};
    std::size_t cursor{};
    while (cursor < position) {
        const auto next_open = opening(block, tag, cursor);
        const auto next_close = closing(block, tag, cursor);
        if (next_open < next_close && next_open < position) {
            ++depth;
            cursor = next_open + 1;
        } else if (next_close != std::string_view::npos && next_close < position) {
            if (depth != 0) {
                --depth;
            }
            cursor = next_close + 2;
        } else {
            break;
        }
    }
    return depth;
}

constexpr bool unsigned_integer(std::string_view text, std::uint64_t &result)
{
    text = trim(text);
    if (text.empty()) {
        return false;
    }
    std::uint64_t base = 10;
    if (text.size() > 2 && text[0] == '0' && (text[1] == 'x' || text[1] == 'X')) {
        base = 16;
        text.remove_prefix(2);
    }
    if (text.empty()) {
        return false;
    }
    result = 0;
    for (const char character : text) {
        std::uint64_t digit{};
        if (character >= '0' && character <= '9') {
            digit = static_cast<std::uint64_t>(character - '0');
        } else if (base == 16 && character >= 'a' && character <= 'f') {
            digit = static_cast<std::uint64_t>(character - 'a' + 10);
        } else if (base == 16 && character >= 'A' && character <= 'F') {
            digit = static_cast<std::uint64_t>(character - 'A' + 10);
        } else {
            return false;
        }
        if (digit >= base || result > (std::numeric_limits<std::uint64_t>::max() - digit) / base) {
            return false;
        }
        result = result * base + digit;
    }
    return true;
}

constexpr bool boolean(std::string_view text, bool &result)
{
    text = trim(text);
    if (text == "true" || text == "1") {
        result = true;
        return true;
    }
    if (text == "false" || text == "0") {
        result = false;
        return true;
    }
    return false;
}
}// namespace reflection_examples::svd::xml
