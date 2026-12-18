#pragma once

#include <vector>
#include <include/core.hpp>

namespace axiom {

std::vector<float> layout_line(std::vector<float> weights, std::vector<float> sizes, std::vector<float> padding, std::vector<vec2> limits, float size);

void layout_grid(std::vector<float> weights, std::vector<float>& column_sizes, std::vector<float>& element_sizes, std::vector<ivec4> positions, std::vector<float> padding, std::vector<vec2> limits, uint num_columns, float size);

std::vector<float> solve(uint num_steps, float size, vec2 limits0, vec2 limits1, ivec3& tableau_size);

}