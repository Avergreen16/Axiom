#include <ui/widgets/debug_row_widget.hpp>
#include <ui/system.hpp>
#include <ui/layout.hpp>

#include <GLFW/glfw3.h>

namespace axiom {
    
uint64_t debug_row_widget::insert(bool fill) {
    axiom::ui_system& ui_system = axiom::ecs.get_system<axiom::ui_system>();

    debug_row_widget widget;
    widget.position_mode = ui_system.input_state.active_position;
    widget.buffer = ui_system.input_state.active_buffer;
    widget.fill = fill;

    widget.max_width = FLT_MAX;
    widget.min_width = 0.0f;

    return ui_system.insert_widget(widget);
}

void debug_row_widget::init() {
    axiom::ui_system* ui_system = &axiom::ecs.get_system<axiom::ui_system>();

    columns.resize(children.size(), 0.0f);
    row = 0.0f;

    //
    widget_constraint c;
    c.func = [this]() {
        columns.resize(children.size(), 0.0f);
        column_buffers.resize(children.size() - 1, 0.0f);
        row = 0.0f;
    };
    before.push_back(c);

    
    c.func = [this, ui_system]() {
        std::vector<float> sizes;
        std::vector<float> padding;
        std::vector<float> weights;
        std::vector<vec2> limits;

        float prev_pad = NAN;
        for(uint i = 0; i < children.size(); ++i) {
            auto& child = ui_system->widgets[children[i]];

            sizes.push_back(0.0f);
            weights.push_back(child->weight_width);
            limits.push_back({child->min_width, child->max_width});

            float pad = child->buffer.x;

            if(i != 0) {
                pad = glm::max(pad, prev_pad);

                padding.push_back(pad);
            }

            prev_pad = child->buffer.z;
        }

        for(int i = 0; i < 16; ++i) {
            std::vector<float> new_sizes = layout_line(weights, sizes, padding, limits, size.x);
            sizes = new_sizes;
        }
        
        vec2 pos = position;
        for(uint i = 0; i < children.size(); ++i) {
            auto& child = ui_system->widgets[children[i]];
            child->size.x = sizes[i];
            child->size.y = 16;
            child->position = pos;

            pos.x += child->size.x;

            if(i != children.size() - 1) pos.x += padding[i];
        }
    };
    before.push_back(c);

    // position self
    c.func = [this]() {
        vec4 area = {position, size};
        vec2 true_size = vec2(0.0f, row);

        for(int i = 0; i < columns.size(); ++i) {
            true_size.x += columns[i];
            
            if(i != children.size() - 1) true_size.x += column_buffers[i];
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

}