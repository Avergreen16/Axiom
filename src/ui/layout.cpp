#include "layout.hpp"

#include <numeric>

namespace axiom {

std::vector<float> layout_line(std::vector<float> weights, std::vector<float> sizes, std::vector<float> padding, std::vector<vec2> limits, float size) {
    float accum = 0.0f;
    float available = size;

    for(uint i = 0; i < sizes.size(); ++i) {
        float element_size = sizes[i];

        available -= element_size;
        if(i != sizes.size() - 1) available -= padding[i];
    }
    
    for(uint i = 0; i < sizes.size(); ++i) {
        vec2 lim = limits[i];
        
        float element_size = sizes[i];
        vec2 range = lim - element_size;

        bool flex = lim.x != lim.y;

        if(flex && (available < 0 && range.x != 0.0 || available > 0 && range.y != 0.0)) {
            accum += weights[i];
        }
    }
   
    for(uint i = 0; i < sizes.size(); ++i) {
        vec2 lim = limits[i];
        
        float& element_size = sizes[i];
        vec2 range = lim - element_size;

        bool flex = lim.x != lim.y;

        if(flex && (available < 0 && range.x != 0.0 || available > 0 && range.y != 0.0)) {
            element_size = glm::clamp(element_size + weights[i] / accum * available, lim.x, lim.y);
        }
    }

    return sizes;
}

std::vector<float> solve(uint num_steps, float size, vec2 limits0, vec2 limits1) {
    uint num_variables = 10;
    uint num_x_variables = 2;
    uint num_equations = 7;
    std::vector<float> tableau;
    /*
    tableau = {
        1, 1,     0, 0, 0, 0, 1,      0, 0,      size,
        1, 0,     1, 0, 0, 0, 0,      0, 0,      limits0.y,
        0, 1,     0, 1, 0, 0, 0,      0, 0,      limits1.y,
        1, 0,     0, 0, -1, 0, 0,     1, 0,      limits0.x,
        0, 1,     0, 0, 0, -1, 0,     0, 1,      limits1.x,

        1, 1,     0, 0, 0, 0, 0,      0, 0,      0,
        0, 0,     0, 0, 0, 0, 0,     -1, -1,     0,
    };
    */

    tableau = {
        1, 1,     0, 0, 0, 0, 1,      0, 0,      size,
        1, 0,     1, 0, 0, 0, 0,      0, 0,      limits0.y,
        0, 1,     0, 1, 0, 0, 0,      0, 0,      limits1.y,
        1, 0,     0, 0, -1, 0, 0,     1, 0,      limits0.x,
        0, 1,     0, 0, 0, -1, 0,     0, 1,      limits1.x,

        -1, -1,     0, 0, 0, 0, 0,      0, 0,      0,
        0, 0,     0, 0, 0, 0, 0,     -1, -1,     0,
    };

    uint start = num_variables * (num_equations - 1);

    for(uint i = 0; i < num_variables; ++i) {
        uint a = num_variables * 6 + i;
        uint b = num_variables * 3 + i;
        uint c = num_variables * 4 + i;

        tableau[a] += tableau[b];
        tableau[a] += tableau[c];
    }

    // phase 1

    uint total_steps = 0;

    
    while(true) {
        uint step = 0;
        if(total_steps >= num_steps) return tableau;

        float min = 0.0001;
        uint ii = 0xFFFFFFFF;
        for(uint i = 0; i < num_variables - 1; ++i) {
            uint j = start + i;

            if(tableau[j] >= min) {
                ii = i;
                min = tableau[j];
            }
        }

        if(ii == 0xFFFFFFFF) break;

        min = axiom::max_float;
        uint jj = 0xFFFFFFFF;
        for(uint i = 0; i < num_equations - 2; ++i) {
            uint j = num_variables * i + num_variables - 1;

            float v = tableau[j] / tableau[num_variables * i + ii];

            if(v < min && v > 0.0f) {
                jj = i;
                min = tableau[j];
            }
        }

        if(jj == 0xFFFFFFFF) break;

        for(uint i = 0; i < num_equations; ++i) {
            if(i != jj) {

                float current_ii = tableau[num_variables * jj + ii];
                float current = tableau[num_variables * i + ii];

                float ratio = current / current_ii;

                for(uint j = 0; j < num_variables; ++j) {

                    float target_ii = tableau[num_variables * jj + j];
                    float& target = tableau[num_variables * i + j];

                    target -= target_ii * ratio;
                }
            }
        }

        ++total_steps;
        ++step;
    }

    // phase 2

    num_variables -= 2;
    num_equations -= 1;

    std::vector<float> ntableau;
    for(uint i = 0; i < tableau.size(); ++i) {
        if(i % 10 != 7 && i % 10 != 8 && i / 10 < 6) {
            ntableau.push_back(tableau[i]);
        }
    }

    tableau = ntableau;

    start = num_variables * (num_equations - 1);

    ++total_steps;
    if(total_steps >= num_steps) return tableau;

    while(true) {
        uint step = 0;
        if(total_steps >= num_steps) return tableau;

        float min = 0.0001;
        uint ii = 0xFFFFFFFF;
        for(uint i = 0; i < num_variables - 1; ++i) {
            uint j = start + i;

            if(tableau[j] >= min) {
                ii = i;
                min = tableau[j];
            }
        }

        if(ii == 0xFFFFFFFF) break;

        min = axiom::max_float;
        uint jj = 0xFFFFFFFF;
        for(uint i = 0; i < num_equations - 1; ++i) {
            uint j = num_variables * i + num_variables - 1;

            float v = tableau[j] / tableau[num_variables * i + ii];

            if(v < min && v > 0.0f) {
                jj = i;
                min = tableau[j];
            }
        }

        if(jj == 0xFFFFFFFF) break;

        for(uint i = 0; i < num_equations; ++i) {
            if(i != jj) {

                float current_ii = tableau[num_variables * jj + ii];
                float current = tableau[num_variables * i + ii];

                float ratio = current / current_ii;

                for(uint j = 0; j < num_variables; ++j) {

                    float target_ii = tableau[num_variables * jj + j];
                    float& target = tableau[num_variables * i + j];

                    target -= target_ii * ratio;
                }
            }
        }

        ++total_steps;
        ++step;
    }

    return tableau;
}


void layout_grid(std::vector<float> weights, std::vector<float>& column_sizes, std::vector<float>& element_sizes, std::vector<ivec4> positions, std::vector<float> padding, std::vector<vec2> limits, uint num_columns, float size) {
    static uint num_col = 3;
    static uint num_constraints = 6;
    static std::vector<std::vector<float>> q(num_constraints, std::vector<float>(num_col, 0.0f));
    
    for(auto& b : column_sizes) if(glm::isnan(b) || glm::isinf(b)) b = 0.0f;

    static float available;
    static std::vector<vec2> lim;

    static uint iter = 0;

    if(available != size || lim.size() != limits.size() || !(lim == limits) || iter >= 15) {
        iter = 0;
        q = std::vector<std::vector<float>>(num_constraints, std::vector<float>(num_col, 0.0f));
    }

    uint num_variables = 10;
    uint num_x_variables = 2;
    uint num_equations = 7;
    std::vector<float> tableau;
    tableau = {
        1, 1,     0, 0, 0, 0, 1,      0, 0,      size,
        1, 0,     1, 0, 0, 0, 0,      0, 0,      limits[0].y,
        0, 1,     0, 1, 0, 0, 0,      0, 0,      limits[1].y,
        1, 0,     0, 0, -1, 0, 0,     1, 0,      limits[0].x,
        0, 1,     0, 0, 0, -1, 0,     0, 1,      limits[1].x,

        1, 1,     0, 0, 0, 0, 0,      0, 0,      0,
        0, 0,     0, 0, 0, 0, 0,     -1, -1,     0,
    };

    uint start = num_variables * (num_equations - 1);

    for(uint i = 0; i < num_variables; ++i) {
        uint a = num_variables * 6 + i;
        uint b = num_variables * 3 + i;
        uint c = num_variables * 4 + i;

        tableau[a] += tableau[b];
        tableau[a] += tableau[c];
    }

    // phase 1

    
    while(true) {
        uint step = 0;

        float min = 0.0001;
        uint ii = 0xFFFFFFFF;
        for(uint i = 0; i < num_variables - 1; ++i) {
            uint j = start + i;

            if(tableau[j] >= min) {
                ii = i;
                min = tableau[j];
            }
        }

        if(ii == 0xFFFFFFFF) break;

        min = axiom::max_float;
        uint jj = 0xFFFFFFFF;
        for(uint i = 0; i < num_equations - 2; ++i) {
            uint j = num_variables * i + num_variables - 1;

            float v = tableau[j] / tableau[num_variables * i + ii];

            if(v < min && v > 0.0f) {
                jj = i;
                min = tableau[j];
            }
        }

        if(jj == 0xFFFFFFFF) break;

        for(uint i = 0; i < num_equations; ++i) {
            if(i != jj) {

                float current_ii = tableau[num_variables * jj + ii];
                float current = tableau[num_variables * i + ii];

                float ratio = current / current_ii;

                for(uint j = 0; j < num_variables; ++j) {

                    float target_ii = tableau[num_variables * jj + j];
                    float& target = tableau[num_variables * i + j];

                    target -= target_ii * ratio;
                }
            }
        }

        ++step;
    }

    // phase 2

    num_variables -= 2;
    num_equations -= 1;

    std::vector<float> ntableau;
    for(uint i = 0; i < tableau.size(); ++i) {
        if(i % 10 != 7 && i % 10 != 8 && i / 10 < 6) {
            ntableau.push_back(tableau[i]);
        }
    }

    tableau = ntableau;

    start = num_variables * (num_equations - 1);

    while(true) {
        uint step = 0;

        float min = 0.0001;
        uint ii = 0xFFFFFFFF;
        for(uint i = 0; i < num_variables - 1; ++i) {
            uint j = start + i;

            if(tableau[j] >= min) {
                ii = i;
                min = tableau[j];
            }
        }

        if(ii == 0xFFFFFFFF) break;

        min = axiom::max_float;
        uint jj = 0xFFFFFFFF;
        for(uint i = 0; i < num_equations - 1; ++i) {
            uint j = num_variables * i + num_variables - 1;

            float v = tableau[j] / tableau[num_variables * i + ii];

            if(v < min && v > 0.0f) {
                jj = i;
                min = tableau[j];
            }
        }

        if(jj == 0xFFFFFFFF) break;

        for(uint i = 0; i < num_equations; ++i) {
            if(i != jj) {

                float current_ii = tableau[num_variables * jj + ii];
                float current = tableau[num_variables * i + ii];

                float ratio = current / current_ii;

                for(uint j = 0; j < num_variables; ++j) {

                    float target_ii = tableau[num_variables * jj + j];
                    float& target = tableau[num_variables * i + j];

                    target -= target_ii * ratio;
                }
            }
        }

        ++step;
    }
    
    /*
    for(uint i = 0; i < num_equations; ++i) {
        for(uint j = 0; j < num_variables; ++j) {
            uint ii = num_variables * i + j;

            std::cout << variables[ii] << " ";
        }

        std::cout << "\n";
    }
    std::cout << "\n";
    */

    column_sizes.resize(num_x_variables);
    for(uint i = 0; i < num_x_variables; ++i) {
        for(uint j = 0; j < num_equations; ++j) {
            uint ii = num_variables * j + i;

            if(tableau[ii] > 0.01) {
                column_sizes[i] = tableau[num_variables * j + num_variables - 1];
                break;
            }
        }
    }
    
    for(uint i = 0; i < element_sizes.size(); ++i) {
        float element_size = 0.0;
        
        ivec4 widget_pos = positions[i];
        for(uint j = 0; j < widget_pos.z; ++j) {
            uint p = j + widget_pos.x;

            element_size += column_sizes[p];
        }
        
        vec2 lim = limits[i];

        //element_size = glm::clamp(element_size, lim.x, lim.y);

        element_sizes[i] = element_size;
    }
}

/*

    
    float accum = 0.0f;

    std::vector<uint> is(element_sizes.size());
    for(uint i = 0; i < is.size(); ++i) {
        is[i] = i;
    }

    std::sort(is.begin(), is.end(), 
        [&positions](const uint& a, const uint& b) {
            return positions[a].z < positions[b].z || a < b;
        }
    );

    //

    std::vector<float> column_weights = weights;
    //std::vector<float>& column_size = column_sizes;
    std::vector<float> column_growth(weights.size(), 0.0f);

    uint start = 0;
    uint end = 0;

    while(true) {
        if(end == is.size()) break;

        for(uint i = start; i < is.size(); ++i) {
            if(is.size() == i + 1 || positions[is[i]].z != positions[is[i + 1]].z) {
                end = i + 1;
                break;
            }
        }

        ivec2 range = {start, end};
        start = end;

        std::vector<uint> js(is.begin() + range.x, is.begin() + range.y);

        for(uint i : js) {
            ivec4 widget_pos = positions[i];

            vec2 limit = limits[i];
            float size = element_sizes[i];
            
            float space = 0.0f;
            for(uint k = 0; k < widget_pos.z; ++k) {
                uint p = k + widget_pos.x;

                space += column_sizes[p];
            }

            if(limit.x != limit.y && size < limit.y && space < limit.y) {
                std::vector<float> update = std::vector<float>(weights.size(), 0.0f);

                float split = widget_pos.z;
                float diff = (limit.y - space);

                for(uint j = 0; j < widget_pos.z; ++j) {
                    uint p = j + widget_pos.x;

                    update[p] = glm::max(update[p], diff / split);
                }
                
                for(uint i = 0; i < update.size(); ++i) column_sizes[i] += update[i];
            }
        }
    }
    
    float current_size = std::accumulate(column_sizes.begin(), column_sizes.end(), 0.0f);
    float delta = glm::max(0.0f, (current_size - size) / column_sizes.size());

    std::vector<float> deltas(weights.size(), delta);
    std::vector<bool> dbools(weights.size(), true);
    uint n = weights.size();

    for(uint i = 0; i < weights.size(); ++i) { 
        float change = 0.0f;
        if(column_sizes[i] - deltas[i] < 0.0f) {
            float target = 0.0f;
            float current = column_sizes[i] - deltas[i];

            change = target - current;

            dbools[i] = false;
            --n;

            deltas[i] = column_sizes[i];
            
            change /= n;
        }

        if(!dbools[i]) {
            for(uint j = 0; j < weights.size(); ++j) {
                if(dbools[j]) deltas[j] += change;
            }
        }
    }
    for(uint i = 0; i < weights.size(); ++i) { 
        column_sizes[i] -= deltas[i];
    }

    for(uint i : is) {
        float element_size = 0.0;
        
        ivec4 widget_pos = positions[i];
        for(uint j = 0; j < widget_pos.z; ++j) {
            uint p = j + widget_pos.x;

            element_size += column_sizes[p];
        }
        
        vec2 lim = limits[i];

        element_size = glm::clamp(element_size, lim.x, lim.y);

        element_sizes[i] = element_size;
    }
    */

/*
std::vector<float> layout_weights_stack(std::vector<float> weights, std::vector<float> sizes, std::vector<float> padding, std::vector<vec2> limits, float size) {
    float max = 0.0;

    for(uint i = 0; i < sizes.size(); ++i) {
        if(limits[i].x == limits[i].y) sizes[i] = limits[i].x;
        else if(weights[i] != 0.0) sizes[i] = glm::clamp(sizes[i], limits[i].x, glm::min(limits[i].y, size));

        max = glm::max(sizes[i], max);
    }

    for(uint i = 0; i < sizes.size(); ++i) {
        if(weights[i] == 0.0) sizes[i] = glm::clamp(sizes[i], limits[i].x, glm::min(limits[i].y, max));
    }

    return sizes;
}
*/

/* FLAG

for grids, take all of the rows and make a normalized weight for each, that sum up to one (divide each weight by the sum of all weights in the row, counting each widget once, regardless of the number of column spaces it takes up)
then assign a weight to each column that is the sum of all the weights in that column, and solve normally (like a single row), then distribute (still need to decide how to handle widgets that take up more than one row space)

*/

}