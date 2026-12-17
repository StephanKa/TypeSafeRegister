#pragma once

#include <algorithm>
#include <array>
#include <ranges>
#include <string_view>

namespace reflection_examples {
constexpr bool is_space(char character)
{
    return character == ' ' || character == '\n' || character == '\r' || character == '\t';
}

constexpr std::string_view trim(std::string_view text)
{
    while (!text.empty() && is_space(text.front())) {
        text.remove_prefix(1);
    }
    while (!text.empty() && is_space(text.back())) {
        text.remove_suffix(1);
    }
    return text;
}

constexpr bool is_cpp_identifier(std::string_view text)
{
    constexpr std::array keywords{ "alignas",
        "alignof",
        "and",
        "asm",
        "auto",
        "bitand",
        "bitor",
        "bool",
        "break",
        "case",
        "catch",
        "char",
        "class",
        "compl",
        "concept",
        "const",
        "consteval",
        "constexpr",
        "constinit",
        "continue",
        "co_await",
        "co_return",
        "co_yield",
        "decltype",
        "default",
        "delete",
        "do",
        "double",
        "else",
        "enum",
        "explicit",
        "export",
        "extern",
        "false",
        "float",
        "for",
        "friend",
        "goto",
        "if",
        "inline",
        "int",
        "long",
        "mutable",
        "namespace",
        "new",
        "noexcept",
        "not",
        "nullptr",
        "operator",
        "or",
        "private",
        "protected",
        "public",
        "register",
        "reinterpret_cast",
        "requires",
        "return",
        "short",
        "signed",
        "sizeof",
        "static",
        "struct",
        "switch",
        "template",
        "this",
        "thread_local",
        "throw",
        "true",
        "try",
        "typedef",
        "typeid",
        "typename",
        "union",
        "unsigned",
        "using",
        "virtual",
        "void",
        "volatile",
        "while",
        "xor" };

    const auto is_alpha = [](char character) { return (character >= 'a' && character <= 'z') || (character >= 'A' && character <= 'Z') || character == '_'; };
    const auto is_digit = [](char character) { return character >= '0' && character <= '9'; };

    if (text.empty() || !is_alpha(text.front())) {
        return false;
    }
    if (!std::ranges::all_of(text.substr(1), [&](char character) { return is_alpha(character) || is_digit(character); })) {
        return false;
    }
    for (std::string_view keyword : keywords) {
        if (text == keyword) {
            return false;
        }
    }
    return true;
}
}// namespace reflection_examples
