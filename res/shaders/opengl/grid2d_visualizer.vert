#version 460 core

layout(location = 0) in vec2 position;

layout(location = 0) uniform mat4 view;
layout(location = 1) uniform mat4 proj;

void main() {
    gl_Position = vec4(position, 0.5, 1.0);
}