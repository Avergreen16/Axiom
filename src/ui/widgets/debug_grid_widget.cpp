#include <ui/widgets/debug_grid_widget.hpp>
#include <ui/system.hpp>
#include <ui/layout.hpp>

#include <GLFW/glfw3.h>

namespace axiom {
    
uint64_t debug_grid_widget::insert(bool fill) {
    axiom::ui_system& ui_system = axiom::ecs.get_system<axiom::ui_system>();

    debug_grid_widget widget;
    widget.position_mode = ui_system.input_state.active_position;
    widget.buffer = ui_system.input_state.active_buffer;
    widget.fill = fill;

    widget.max_width = FLT_MAX;
    widget.min_width = 0.0f;

    return ui_system.insert_widget(widget);
}

void debug_grid_widget::init() {
    axiom::ui_system* ui_system = &axiom::ecs.get_system<axiom::ui_system>();
    static float row = 16;

    //columns.resize(children.size(), 0.0f);

    //
    widget_constraint c;
    c.func = [this]() {
        //columns.resize(children.size(), 0.0f);
        //row = 0.0f;
    };
    before.push_back(c);

    
    c.func = [this, ui_system]() {
        std::vector<float> sizes(num_columns, 0.0);
        std::vector<float> padding;
        std::vector<vec2> limits;

        float prev_pad = NAN;
        for(uint i = 0; i < children.size(); ++i) {
            auto& child = ui_system->widgets[children[i]];

            limits.push_back({child->min_width, child->max_width});

            float pad = child->buffer.x;

            if(i != 0) {
                pad = glm::max(pad, prev_pad);

                padding.push_back(pad);
            }

            prev_pad = child->buffer.z;
        }

        std::vector<float> element_sizes(children.size(), 0.0f);

        for(int i = 0; i < 16; ++i) {
            layout_grid(column_weights, sizes, element_sizes, locations, {}, limits, num_columns, size.x);
        }

        for(uint i = 0; i < children.size(); ++i) {
            auto& child = ui_system->widgets[children[i]];

            float size = element_sizes[i];
            float floating_size = 0.0f;
            vec2 pos = vec2(0.0f);

            for(uint j = 0; j < locations[i].z; ++j) {
                floating_size += sizes[j + locations[i].x];
            }
            for(uint j = 0; j < locations[i].x; ++j) {
                pos.x += sizes[j];
            }
            for(uint j = 0; j < locations[i].y; ++j) {
                pos.y += row;
            }

            child->size.x = size;
            
            child->size.y = row;

            child->position = pos + vec2((floating_size - size) * 0.5f, 0.0f);

            //if(i != children.size() - 1) pos.x += padding[i];
        }

        columns = sizes;
    };
    before.push_back(c);

    // position self
    c.func = [this]() {
        vec4 area = {position, size};
        vec2 true_size = vec2(0.0f, row * 2);

        for(int i = 0; i < columns.size(); ++i) {
            true_size.x += columns[i];
            
            //if(i != children.size() - 1) true_size.x += column_buffers[i];
        }

        switch(position_mode) {
            case axiom::position_mode::BOTTOM_LEFT: {
                // do nothing
                break;
            }
            case axiom::position_mode::BOTTOM_CENTER: {
                position.x = position.x + (size.x - true_size.x) * 0.5f;
                break;
            }
            case axiom::position_mode::BOTTOM_RIGHT: {
                position.x = position.x + (size.x - true_size.x);
                break;
            }
            case axiom::position_mode::CENTER_LEFT: {
                position.y = position.y + (size.y - true_size.y) * 0.5f;
                break;
            }
            case axiom::position_mode::CENTER: {
                position.y = position.y + (size.y - true_size.y) * 0.5f;
                position.x = position.x + (size.x - true_size.x) * 0.5f;
                break;
            }
            case axiom::position_mode::CENTER_RIGHT: {
                position.y = position.y + (size.y - true_size.y) * 0.5f;
                position.x = position.x + (size.x - true_size.x);
                break;
            }
            case axiom::position_mode::TOP_LEFT: {
                position.y = position.y + (size.y - true_size.y);
                break;
            }
            case axiom::position_mode::TOP_CENTER: {
                position.y = position.y + (size.y - true_size.y);
                position.x = position.x + (size.x - true_size.x) * 0.5f;
                break;
            }
            case axiom::position_mode::TOP_RIGHT: {
                position.y = position.y + (size.y - true_size.y);
                position.x = position.x + (size.x - true_size.x);
                break;
            }
        }
    };
    before.push_back(c);
}

void debug_grid_widget::set_location(ivec2 location, ivec2 size) {
    locations.push_back({location, size});
}

}