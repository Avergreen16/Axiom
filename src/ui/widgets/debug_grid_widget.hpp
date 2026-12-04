#pragma once

#include <ui/widget_base.hpp>

namespace axiom {

struct debug_grid_widget : container_widget {
    uint num_columns = 3;

    std::vector<float> column_weights = {1.0, 1.0, 1.0};
    std::vector<float> rows;
    std::vector<float> columns;
    std::vector<ivec4> locations;

    bool fill = false;

    static ulong insert(bool fill = false);
    
    void init();
    void set_location(ivec2 location, ivec2 size);
};

}