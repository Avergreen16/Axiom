#include <ui/system.hpp>
#include <ui/cursor.hpp>

#include <GLFW/glfw3.h>

#include <set>

namespace axiom {

ui_system::ui_system() {
    
}
    
void ui_system::init() {
    //auto& render_system = axiom::ecs.get_system<axiom::render_system>();

    font_handler.init();

    //font_handler.process("external/axiom/res/fonts/cozette.bdf", "test");
    //font_handler.process("external/axiom/res/fonts/axiom-default.bdf", "test");
    //font_handler.process("external/axiom/res/fonts/spleen.bdf", "test");
    //font_handler.process("external/axiom/res/fonts/unifont-17.0.04.bdf", "test");
    
    //font_handler.process("res/JetBrainsMono-Regular.ttf", "test");
}

void ui_system::input_root(int delta) {
    while(input_state.depth > delta) {
        if(widgets[input_state.current_widget]->parent == NULL_WIDGET) break;
        input_state.current_widget = widgets[input_state.current_widget]->parent;
        --input_state.depth;
    }
    input_state.attachment = 0;
}

void ui_system::input_step(int delta) {
    for(int i = 0; i < delta; ++i) {
        if(widgets[input_state.current_widget]->parent == NULL_WIDGET) break;
        input_state.current_widget = widgets[input_state.current_widget]->parent;
        --input_state.depth;
    }
    if(widgets[input_state.current_widget]->parent != NULL_WIDGET) {
        input_state.attachment = dynamic_cast<axiom::container_widget*>(widgets[input_state.current_widget].get())->child_attachments.back();
    } else {
        input_state.attachment = 0;
    }
}

void ui_system::input_reset() {
    input_state.current_widget = NULL_WIDGET;
    input_state.depth = 0;
    input_state.attachment = 0;

    position(axiom::position_mode::TOP_LEFT);
    buffer(vec4(0.0f));
}

void ui_system::input_z(float z) {
    input_state.z = z;
}

void ui_system::position(axiom::position_mode mode) {
    input_state.active_position = mode;
}
void ui_system::buffer(vec4 buffer) {
    input_state.active_buffer = buffer;
}

void ui_system::make_dirty(ulong root) {
    std::vector<ulong> path;
    std::vector<ulong> child_ids;

    //

    path = {root};
    child_ids = {0};
    while(true) {
        if(path.size() == 0) break;

        auto& widget = widgets[path.back()];
        auto* container = widget->container();

        widget->dirty = true;

        if(container && container->children.size() <= child_ids.back() || !container) {
            // go up
            path.pop_back();
            child_ids.pop_back();
        } else {
            if(container) path.push_back(container->children[child_ids.back()]);

            ++child_ids.back();
            child_ids.push_back(0);
        }

    }
}

void ui_system::solve_constraints() {
    std::vector<ulong> roots;
    for(auto& [key, widget] : widgets) {
        if(widget->parent == NULL_WIDGET) roots.push_back(key);
    }

    for(ulong root : roots) {
        measure(root);
    }
}


void ui_system::measure(ulong root) {
    std::vector<ulong> path = {root};
    std::vector<ulong> child_ids = {0};
    while(true) {
        if(path.size() == 0) break;

        auto& widget = widgets[path.back()];
        auto* container = widget->container();

        if(child_ids.back() == 0) {
            for(auto& f : widget->before) f.func();
        }

        if(container && container->children.size() <= child_ids.back() || !container) {
            for(auto& f : widget->after) f.func();

            // go up
            path.pop_back();
            child_ids.pop_back();
        } else {
            if(container) path.push_back(container->children[child_ids.back()]);

            ++child_ids.back();
            child_ids.push_back(0);
        }
    }
    
    for(auto& [key, widget] : widgets) widget->dirty = true;
}

void ui_system::input_set(ulong w) {
    input_state.current_widget = w;

    uint32_t d = 0;
    while(true) {
        if(input_state.current_widget == NULL_WIDGET) break;
        input_state.current_widget = widgets[input_state.current_widget]->parent;
        
        ++d;
    }

    input_state.current_widget = w;
    input_state.depth = d;
}

void ui_system::call() {
    auto& render_system = axiom::ecs.get_system<axiom::render_system>();
    virtual_screen = render_system.ctx->size;
    
    target_textures.clear();
    
    handle_capture();

    copy = false;
    paste = false;
    copy_strings.clear();
    if(render_system.ctx->pressed_buttons.contains(axiom::input_code::KEY_V) && render_system.ctx->input_map[axiom::input_code::KEY_LEFT_CTRL]) paste = true;
    if(render_system.ctx->pressed_buttons.contains(axiom::input_code::KEY_C) && render_system.ctx->input_map[axiom::input_code::KEY_LEFT_CTRL] && !paste) copy = true;

    vertices.clear();
    cursor.cursor_mode = axiom::cursor_mode::DEFAULT;

    //do_layout();

    std::vector<vec4> sizes;
    sizes.reserve(widgets.size());
    for(auto& [key, widget] : widgets) sizes.push_back(vec4(widget->position, widget->size));

    float tolerance = 0.1f;

    std::vector<ulong> roots;
    for(auto& [key, widget] : widgets) if(widget->parent == NULL_WIDGET) roots.push_back(key);

    std::vector<axiom::text*> text;

    for(auto& [ulong, w] : widgets) {
        auto t = w->get_text();
        text.insert(text.end(), t.begin(), t.end());
    }
    
    for(auto& t : text) {
        t->call();
        t->shape();
    }

    //

    for(int i = 0; i < 16; ++i) {
        solve_constraints();
        
        for(auto& t : text) {
            t->measure();
        }
        
        /*
        for(auto& [key, widget] : widgets) {
            for(Text& text : widget->texts) text.call();
        }*/
        
        std::vector<vec4> new_sizes;
        new_sizes.reserve(widgets.size());
        for(auto& [key, widget] : widgets) new_sizes.push_back(vec4(widget->position, widget->size));

        bool finish = true;
        for(int i = 0; i < new_sizes.size(); ++i) {
            vec4 diff = sizes[i] - new_sizes[i];
            float d = abs(diff.x) + abs(diff.y) + abs(diff.z) + abs(diff.w);
            if(d > tolerance) finish = false;
        }

        //if(finish) break;

        sizes = new_sizes;
    }

    if(text_capture != NULL_WIDGET && widgets.contains(text_capture)) {
        if(render_system.ctx->pressed_buttons.contains(axiom::input_code::MOUSE_LEFT) && !render_system.ctx->input_map[axiom::input_code::KEY_LEFT_SHIFT]) {
            cursor_anchor = render_system.ctx->cursor_pos;
            
            for(int i = 0; i < selections.size(); ++i) {
                auto& sel = selections[i];

                sel.text->select_vertices.clear();
                selections.erase(selections.begin() + i);
                --i;
            }
        }

        if(render_system.ctx->input_map[axiom::input_code::MOUSE_LEFT]) {
            cursor_pos = render_system.ctx->cursor_pos;

            std::vector<axiom::text*> child_texts;
            //

            std::vector<uint64_t> path = {text_capture};
            std::vector<uint64_t> child_ids = {0};
            
            while(true) {
                if(path.size() == 0) break;

                auto& widget = widgets[path.back()];
                auto* container = widget->container();

                if(child_ids.back() == 0) {
                    auto text = widget->get_text();
                    
                    for(auto t : text) {
                        child_texts.push_back(t);
                    }
                }

                if(container && container->children.size() <= child_ids.back() || !container) {
                    // go up
                    path.pop_back();
                    child_ids.pop_back();
                } else {
                    if(container) path.push_back(container->children[child_ids.back()]);

                    ++child_ids.back();
                    child_ids.push_back(0);
                }
            }

            uint index = 0;
            for(auto& t : child_texts) {
                text_selection* sel = nullptr;

                uint c = 0;
                for(text_selection& s : selections) {
                    if(s.text == t) {
                        sel = &s;
                        break;
                    }
                    ++c;
                }
                if(sel == nullptr) {
                    text_selection nsel;

                    ivec2 range;
                    bool flag = select(*t, cursor_anchor, cursor_pos, range);

                    if(flag) {
                        nsel.text = t;
                        nsel.start = range.x;
                        nsel.end = range.y;
                        nsel.origin = t->position;

                        selections.push_back(nsel);
                    }
                } else {
                    vec2 current_origin = t->position;
                    vec2 offset = current_origin - sel->origin;

                    ivec2 range;
                    bool flag = select(*t, cursor_anchor + offset, cursor_pos, range);

                    if(flag) {
                        sel->start = range.x;
                        sel->end = range.y;
                    } else {
                        selections.erase(selections.begin() + c);
                    }
                }

                ++index;
            }
        }
    }
    //
    
    std::vector<ui_vertex> selection_vertices;
    for(text_selection& sel : selections) {
        auto mesh = mesh_selection(*sel.text, {sel.start, sel.end});

        sel.text->select_vertices = mesh;
    }

    vec2 cursor_pos = vec2(0.0f);

    for(auto& t : text) t->touch();
    font_handler.touch_texture();

    handle_clip();

    // mesh

    text_cursor = false;
    if(text_capture != NULL_WIDGET) {
        std::set<uint64_t> c;
        uint32_t n_focused = 0;
        
        std::vector<uint64_t> path = {text_capture};
        std::vector<uint64_t> child_ids = {0};
        //

        cursor_pos = render_system.ctx->cursor_pos;
        
        while(true) {
            if(path.size() == 0) break;

            auto& widget = widgets[path.back()];
            auto* container = widget->container();

            if(child_ids.back() == 0) {
                c.insert(path.back());
            }

            if(container && container->children.size() <= child_ids.back() || !container) {
                // go up
                path.pop_back();
                child_ids.pop_back();
            } else {
                if(container) path.push_back(container->children[child_ids.back()]);

                ++child_ids.back();
                child_ids.push_back(0);
            }
        }

        /*
        for(auto& [key, widget] : widgets) {
            if(c.contains(key)) {
                for(auto& text : widget->text) {
                    //text->select(vec4(cursor_anchor, cursor_pos), render_system.ctx->pressed_buttons.contains(axiom::input_code::MOUSE_LEFT));

                    //if(text->select_range.x != -1) {
                    //    text_cursor = true;
                    //}
                    //if(text->focused) ++n_focused;
                }
            } else {
                for(auto& text : widget->text) {
                    //text->v_select.clear();
                    //text->select_range = vec2(-1);
                    //text->select(vec4(-1));
                }
            }
        }
        */
        
        if(n_focused) isolate_selection = true;
        else isolate_selection = false;
    }

    //
    
    roots.clear();
    for(auto& [key, widget] : widgets) if(widget->parent == NULL_WIDGET) roots.push_back(key);

    for(ulong root : roots) {
        std::vector<ulong> path = {root};
        std::vector<ulong> child_ids = {0};

        while(true) {
            if(path.size() == 0) break;

            auto& widget = widgets[path.back()];
            auto* container = widget->container();

            vec2 children_size = vec2(0.0f);

            if(child_ids.back() == 0) {
                widget->mesh();

                vertices.insert(vertices.end(), widget->vertices_before.begin(), widget->vertices_before.end());
            }

            if(container && container->children.size() <= child_ids.back() || !container) {
                vertices.insert(vertices.end(), widget->vertices_after.begin(), widget->vertices_after.end());

                // go up
                path.pop_back();
                child_ids.pop_back();
            } else {
                if(container) path.push_back(container->children[child_ids.back()]);

                ++child_ids.back();
                child_ids.push_back(0);
            }
        }
    }

    vertices.insert(vertices.end(), selection_vertices.begin(), selection_vertices.end());

    for(ulong k : delete_buffer) {
        if(widgets.contains(k)) widgets[k]->on_delete();

        widgets.erase(k);
    }
    delete_buffer.clear();

    roots.clear();
    for(auto& [key, widget] : widgets) if(widget->parent == NULL_WIDGET) roots.push_back(key);
    
    for(ulong root : roots) {
        std::vector<ulong> path = {root};
        std::vector<ulong> child_ids = {0};
        //

        std::vector<ulong> widget_ids;

        path = {root};
        child_ids = {0};
        while(true) {
            if(path.size() == 0) break;

            auto& widget = widgets[path.back()];
            auto* container = widget->container();

            if(child_ids.back() == 0) widget_ids.push_back(path.back());

            if(container && container->children.size() <= child_ids.back() || !container) {
                // go up
                path.pop_back();
                child_ids.pop_back();
            } else {
                if(container) path.push_back(container->children[child_ids.back()]);

                ++child_ids.back();
                child_ids.push_back(0);
            }
        }

        for(ulong i : widget_ids) {
            if(widgets.contains(i)) {
                auto& widget = widgets[i];
                widget->handle_inputs();
            }
        }
    }
    
    if(render_system.ctx->cursor_hidden && !render_system.ctx->cursor_disabled && render_system.ctx->cursor_in_window()) {
        std::vector<ui_vertex> cursor_vertices = mesh_cursor(cursor.cursor_mode, render_system.ctx->cursor_pos);

        vertices.insert(vertices.end(), cursor_vertices.begin(), cursor_vertices.end());
    } else if(!render_system.ctx->cursor_hidden && !render_system.ctx->cursor_disabled && render_system.ctx->cursor_in_window()) {
        render_system.ctx->set_cursor(cursor.cursor_mode);
    }

    // text

    /*
    std::vector<uint32_t> delete_indices;

    uint32_t i = 0;
    for(auto& t : text) {
        if(t.use_count() == 1) {
            delete_indices.push_back(i);
        }
        ++i;
    }

    for(auto iter = delete_indices.rbegin(); iter != delete_indices.rend(); ++iter) {
        uint32_t i = *iter;

        text.erase(text.begin() + i);
    }
    */
}

std::vector<ulong> ui_system::get_children(ulong root) {
    std::vector<ulong> keys;
    
    std::vector<ulong> path;
    std::vector<ulong> child_ids;

    path = {root};
    child_ids = {0};
    while(true) {
        if(path.size() == 0) break;

        auto& widget = widgets[path.back()];
        auto* container = widget->container();

        vec2 children_size = vec2(0.0f);

        if(container && container->children.size() <= child_ids.back() || !container) {
            if(widget->self != root) keys.push_back(widget->self);

            // go up
            path.pop_back();
            child_ids.pop_back();
        } else {
            if(container) path.push_back(container->children[child_ids.back()]);

            ++child_ids.back();
            child_ids.push_back(0);
        }
    }

    return keys;
}

void ui_system::erase(std::vector<ulong> ws) {
    for(ulong key : ws) {
        widgets.erase(key);
    }
}

void ui_system::set_attrib(vec2 min_size, vec2 max_size, vec2 weights) {
    auto& widget = widgets[input_state.last_widget];

    if(min_size.x >= 0.0f) widget->min_width = min_size.x;
    if(max_size.x >= 0.0f) widget->max_width = max_size.x;

    if(min_size.y >= 0.0f) widget->min_height = min_size.y;
    if(max_size.y >= 0.0f) widget->max_height = max_size.y;

    if(weights.x >= 0.0f) widget->weight_width = weights.x;
    if(weights.y >= 0.0f) widget->weight_height = weights.y;

    if(widget->min_width == widget->max_width) widget->size.x = widget->min_width;
    if(widget->min_height == widget->max_height) widget->size.y = widget->min_height;
}

void ui_system::handle_capture() {
    auto& render_system = axiom::ecs.get_system<axiom::render_system>();

    capture_data capture_global;
    capture_global.z = 0.0f;
    capture_data capture_text;
    capture_text.z = 0.0f;
    
    //

    std::vector<ulong> roots;
    for(auto& [key, widget] : widgets) if(widget->parent == NULL_WIDGET) roots.push_back(key);

    for(ulong root : roots) {
        std::vector<ulong> path = {root};
        std::vector<ulong> child_ids = {0};

        while(true) {
            if(path.size() == 0) break;

            auto& widget = widgets[path.back()];
            auto* container = widget->container();

            if(child_ids.back() == 0) {
                capture_data data = widget->handle_capture();

                if(data.capture) {
                    if(capture_global.z <= data.z) {
                        capture_global = data;
                        capture_text = data;
                    }
                }
            }

            if(container && container->children.size() <= child_ids.back() || !container) {
                vertices.insert(vertices.end(), widget->vertices_after.begin(), widget->vertices_after.end());

                // go up
                path.pop_back();
                child_ids.pop_back();
            } else {
                if(container) path.push_back(container->children[child_ids.back()]);

                ++child_ids.back();
                child_ids.push_back(0);
            }
        }
    }
    
    hover_capture = capture_global.key;

    if(render_system.ctx->pressed_buttons.contains(axiom::input_code::MOUSE_LEFT)) {
        click_capture = hover_capture;
        if(capture_text.text_capture) text_capture = capture_text.key;
    }
    if(!render_system.ctx->input_map[axiom::input_code::MOUSE_LEFT]) {
        click_capture = NULL_WIDGET;
        text_capture = NULL_WIDGET;
    }
}

void ui_init() {
    axiom::ecs.register_system(axiom::ui_system());
    
    //static axiom::font_asset default_font = axiom::font_asset::load(axiom::ecs.get_system<axiom::render_system>().resource_root + "/fonts/axiom_default.bdf");
    //axiom::ecs.get_system<axiom::ui_system>().font_assets = {&default_font};
    
    //axiom::texture font_tex = std::move(axiom::texture(default_font.texture, axiom::texture_format::RGBA8));
    //axiom::ecs.get_system<axiom::render_system>().textures.emplace("font_axiom_default", std::move(font_tex));
}

/*
does erase
0 0 1 
0 0 2 3 
0 0 2 4 
0 0 2 5 
0 0 2 
0 0 6 7 8 
0 0 6 7 
0 0 6 
1 9 10 
1 9 11 
1 9 12 
1 9 13 
1 9 

15 0 16 
15 0 2 3 
15 0 2 4 
15 0 2 5 
15 0 2 
15 0 6 7 8 
15 0 6 7 
15 0 6 
15

does NOT erase
0 0 1 
0 0 2 3 
0 0 2 4 
0 0 2 5 
0 0 2 
0 0 6 7 8 
0 0 6 7 
0 0 6 
1 9 10 
1 9 11 
1 9 12 
1 9 13 
1 9 

15 0 16 
15

*/

void ui_system::handle_clip() {
    std::vector<ulong> roots;
    for(auto& [key, widget] : widgets) if(widget->parent == NULL_WIDGET) roots.push_back(key);

    clip_spaces.clear();
    
    uint n = 0;

    for(ulong root : roots) {
        std::vector<ulong> path = {root};
        std::vector<uint> path_clip = {};
        std::vector<ulong> child_ids = {0};
        //

        std::vector<ulong> widget_ids;

        path = {root};
        child_ids = {0};
        while(true) {
            if(path.size() == 0) break;

            auto& widget = widgets[path.back()];
            auto* container = widget->container();

            if(container) {
                bool d = false;
                if(child_ids.back() == 0) {
                    if(container->attachments.size()) {
                        for(auto& attachment : container->attachments) attachment.clip = 0xFFFFFFFF;
                    }
                    // going down

                    if(container->has_clip) {
                        clip_space space;
                        if(path_clip.size()) space.parent = path_clip.back();

                        clip_spaces.push_back(space);

                        path_clip.push_back(clip_spaces.size() - 1);
                        container->clip = path_clip.back();
                    } else {
                        if(path_clip.size() == 0) path_clip.push_back(0xFFFFFFFF);
                        else path_clip.push_back(path_clip.back());

                        container->clip = path_clip.back();
                    }

                    d = true;
                }

                if(container && container->children.size() <= child_ids.back() || !container) {
                    // go up
                    path.pop_back();
                    path_clip.pop_back();
                    child_ids.pop_back();

                    if(widget->parent != NULL_WIDGET) {
                        auto* wparent = dynamic_cast<axiom::container_widget*>(widgets[widget->parent].get());
                        if(wparent->attachments.size() && wparent->children.size()) {
                            path_clip.pop_back();
                            path.pop_back();
                        }
                    }
                } else {
                    // go down

                    if(container->attachments.size()) {
                        path.push_back(container->child_attachments[child_ids.back()]);
                        if(container->attachments[container->child_attachments[child_ids.back()]].has_clip) {
                            if(container->attachments[container->child_attachments[child_ids.back()]].clip == 0xFFFFFFFF) {
                                clip_space space;
                                if(path_clip.size()) space.parent = path_clip.back();

                                clip_spaces.push_back(space);

                                container->attachments[container->child_attachments[child_ids.back()]].clip = clip_spaces.size() - 1;
                            }

                            path_clip.push_back(container->attachments[container->child_attachments[child_ids.back()]].clip);
                        } else {
                            container->attachments[container->child_attachments[child_ids.back()]].clip = path_clip.back();
                            path_clip.push_back(path_clip.back());
                        }
                        
                    }
                    
                    if(container) path.push_back(container->children[child_ids.back()]);

                    ++child_ids.back();
                    child_ids.push_back(0);   
                }
            } else {
                if(widget->has_clip) {
                    clip_space space;
                    if(path_clip.size()) space.parent = path_clip.back();

                    clip_spaces.push_back(space);

                    path_clip.push_back(clip_spaces.size() - 1);
                    widget->clip = path_clip.back();
                } else {
                    if(path_clip.size() == 0) path_clip.push_back(0xFFFFFFFF);
                    else path_clip.push_back(path_clip.back());

                    widget->clip = path_clip.back();
                }

                path.pop_back();
                path_clip.pop_back();
                child_ids.pop_back();

                if(widget->parent != NULL_WIDGET) {
                    auto* wparent = dynamic_cast<axiom::container_widget*>(widgets[widget->parent].get());
                    if(wparent->attachments.size() && wparent->children.size()) {
                        path_clip.pop_back();
                        path.pop_back();
                    }
                }
            }
            
            //for(auto& p : path) std::cout << p << " ";
            //std::cout << "\n";

            
        }
        
        //std::cout << "\n";
        ++n;
    }

}

float clip_sdf(clip_space& space, vec2 point) {
    vec2 center = (space.range.zw() + space.range.xy()) * 0.5f;
    vec2 half_size = space.range.zw() - center;

    vec2 p = abs(point - center) - half_size + space.radius;

    return glm::min(glm::max(p.x, p.y), 0.0f) + length(glm::max(p, vec2(0.0f))) - space.radius; 
}

bool ui_system::cursor_clip(uint clip, vec2 cursor) {
    uint current_clip = clip;
    while(current_clip != 0xFFFFFFFF) {
        auto& space = clip_spaces[current_clip];

        float sdf = clip_sdf(space, cursor);

        if(sdf > 0.0f) return false;

        current_clip = space.parent;
    }
    return true;
}

void ui_system::input_attach(ulong a) {
    input_state.attachment = a;
}

}
