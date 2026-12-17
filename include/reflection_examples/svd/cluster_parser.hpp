#pragma once

#include "reflection_examples/svd/register_parser.hpp"

namespace reflection_examples::svd::detail {
constexpr std::string_view parent_cluster_name(std::string_view block, std::size_t position)
{
    std::string_view parent;
    std::size_t cursor{};
    while (true) {
        const auto begin = xml::opening(block, "cluster", cursor);
        if (begin == std::string_view::npos || begin >= position) {
            return parent;
        }
        if (const auto candidate = xml::element(block, "cluster", begin); !candidate.empty() && begin + candidate.size() > position) {
            parent = xml::value(candidate, "name");
        }
        cursor = begin + 1;
    }
}

template<std::size_t MaximumRegisters, std::size_t MaximumFields, std::size_t MaximumEnumeratedValues>
constexpr bool parse_cluster(std::string_view block,
  std::string_view parent_name,
  const register_properties &inherited,
  cluster_description<MaximumRegisters, MaximumFields, MaximumEnumeratedValues> &result,
  parse_error &error)
{
    result.name = xml::value(block, "name");
    result.description = xml::value(block, "description");
    result.derived_from = xml::attribute(xml::opening_tag(block), "derivedFrom");
    result.parent_name = parent_name;
    if (result.name.empty()) {
        error = parse_error::missing_name;
        return false;
    }
    if (!is_cpp_identifier(result.name)) {
        error = parse_error::invalid_identifier;
        return false;
    }
    if (!xml::unsigned_integer(xml::value(block, "addressOffset"), result.address_offset) || !dimension(block, result.dimension)) {
        error = parse_error::invalid_integer;
        return false;
    }
    return parse_registers(block, inherited, result.registers, result.register_count, error, 1);
}

template<std::size_t MaximumRegisters, std::size_t MaximumFields, std::size_t MaximumEnumeratedValues, std::size_t MaximumClusters>
constexpr bool parse_clusters(std::string_view block,
  const register_properties &inherited,
  std::array<cluster_description<MaximumRegisters, MaximumFields, MaximumEnumeratedValues>, MaximumClusters> &clusters,
  std::size_t &count,
  parse_error &error)
{
    std::size_t cursor{};
    while (true) {
        const auto begin = xml::opening(block, "cluster", cursor);
        if (begin == std::string_view::npos) {
            return true;
        }
        const auto cluster_block = xml::element(block, "cluster", begin);
        if (cluster_block.empty()) {
            error = parse_error::missing_value;
            return false;
        }
        if (count == MaximumClusters) {
            error = parse_error::too_many_clusters;
            return false;
        }
        if (!parse_cluster(cluster_block, parent_cluster_name(block, begin), inherited, clusters[count++], error)) {
            return false;
        }
        cursor = begin + 1;
    }
}
}// namespace reflection_examples::svd::detail
