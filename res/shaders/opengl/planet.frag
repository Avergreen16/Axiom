#version 460 core

layout(binding = 0) uniform sampler3D noise_texture;
//layout(binding = 0) uniform sampler2D cubemap;

layout(location = 0) out vec4 frag_color;
layout(location = 1) out vec4 frag_normal;
layout(location = 2) out vec4 frag_shading;

layout(location = 0) uniform mat4 model;
layout(location = 1) uniform mat4 view;
layout(location = 2) uniform mat4 proj;
layout(location = 3) uniform float radius;
layout(location = 4) uniform float time;

layout(location = 0) in vec2 cs;
layout(location = 1) flat in mat4 inv_model;
layout(location = 5) flat in mat4 inv_view;
layout(location = 9) flat in mat4 inv_proj;

//

mat3 rotateAxis(vec3 axis, float angle) {
    axis = normalize(axis);
    float s = sin(angle);
    float c = cos(angle);
    float oc = 1.0 - c;

    return mat3(
        oc * axis.x * axis.x + c,           oc * axis.x * axis.y - axis.z * s,  oc * axis.z * axis.x + axis.y * s,
        oc * axis.x * axis.y + axis.z * s,  oc * axis.y * axis.y + c,           oc * axis.y * axis.z - axis.x * s,
        oc * axis.z * axis.x - axis.y * s,  oc * axis.y * axis.z + axis.x * s,  oc * axis.z * axis.z + c
    );
}

float map(float value, vec2 range_src, vec2 range_dst) {
    float i = (value - range_src.x) / (range_src.y - range_src.x);
    return i * (range_dst.y - range_dst.x) + range_dst.x; 
}

vec3 hsv(float hue, float saturation, float value) {
    vec3 color;

    float f = fract(hue);

    if(hue < 1) {
        color = vec3(1.0, f, 0.0);
    } else if(hue < 2) {
        color = vec3(1.0 - f, 1.0, 0.0);
    } else if(hue < 3) {
        color = vec3(0.0, 1.0, f);
    } else if(hue < 4) {
        color = vec3(0.0, 1.0 - f, 1.0);
    } else if(hue < 5) {
        color = vec3(f, 0.0, 1.0);
    } else if(hue < 6) {
        color = vec3(1.0, 0.0, 1.0 - f);
    }

    color = color * saturation + (1.0 - saturation);
    color *= value;

    return color;
}

mat3 face_matrices[6] = {
    mat3(vec3(0, 1, 0), vec3(0, 0, 1), vec3(1, 0, 0)),
    mat3(vec3(0, -1, 0), vec3(0, 0, 1), vec3(-1, 0, 0)),
    mat3(vec3(-1, 0, 0), vec3(0, 0, 1), vec3(0, 1, 0)),
    mat3(vec3(1, 0, 0), vec3(0, 0, 1), vec3(0, -1, 0)),
    mat3(vec3(0, 1, 0), vec3(-1, 0, 0), vec3(0, 0, 1)),
    mat3(vec3(0, 1, 0), vec3(1, 0, 0), vec3(0, 0, -1))
};

vec2 face_tex_coords[6] = {
    vec2(1, 1) / vec2(4, 3),
    vec2(3, 1) / vec2(4, 3),
    vec2(2, 1) / vec2(4, 3),
    vec2(0, 1) / vec2(4, 3),
    vec2(1, 2) / vec2(4, 3),
    vec2(1, 0) / vec2(4, 3)
};

in vec2 tex_coord;
in mat4 inverse_proj;
in mat4 inverse_model;

vec3 light_dir = normalize(vec3(-1.0, 1.0, 1.0));


vec3 calculate_flow(vec3 pos, float delta, vec3 scale) {
    /*
    vec3 ddx = vec3(1, 0, 0);
    vec3 ddy = vec3(0, 1, 0);
    vec3 ddz = vec3(0, 0, 1);
    
    float d0 = texture(noise_texture, pos * scale).r;
    float dx = texture(noise_texture, (pos + ddx * delta) * scale).r;
    float dy = texture(noise_texture, (pos + ddy * delta) * scale).r;
    float dz = texture(noise_texture, (pos + ddz * delta) * scale).r;

    vec3 gradient = vec3(dx - d0, dy - d0, dz - d0) / delta;
    vec3 cross_gradient = cross(gradient, normalize(pos));

    return cross_gradient;
    */

    float dx = texture(noise_texture, pos + vec3(0.5, 0.2, 0.9)).r * 2.0 - 1.0;
    float dy = texture(noise_texture, pos + vec3(0.1, 0.6, 0.9)).r * 2.0 - 1.0;
    float dz = texture(noise_texture, pos + vec3(0.2, 0.7, 0.4)).r * 2.0 - 1.0;
    vec3 gradient = vec3(dx, dy, dz);

    vec3 cross_gradient = cross(gradient, normalize(pos));

    return cross_gradient;
}

vec3 calculate_sflow(vec3 pos, vec3 start, out float storm_factor) {
    vec2 s = vec2(0.15, 0.09) * 0.33;

    vec2 q = pos.yz / s;

    float r2 = dot(q, q);

    storm_factor = exp(-0.5 * r2);

    float strength = 0.2;

    vec3 v = vec3(
        0.0,
        -pos.z / (s.y * s.y),
         pos.y / (s.x * s.x)
    );

    return v * storm_factor * strength;
}


/*

vec3 calculate_sflow(vec3 pos, vec3 start) {
    vec2 size = vec2(0.3, 0.12);

    vec2 dir = normalize(start.yz / size);
    float dist = length(start.yz / size);

    float h = 0.6;
    float s = 0.6;
    float a = 1.0 - abs(dist - s) / h;
    if(abs(dist) < s) a = 1.0;
    a = clamp(a, 0.0, 1.0);

    a = smoothstep(0.0, 1.0, a);

    a = min(a, length(start.yz));

    //

    return vec3(0.0, -dir * a * 0.2);
}
*/

vec3 calculate_flow(vec3 start, float time, out vec3 storm_pos, out float storm_factor) {
    vec3 pos = start;
    storm_pos = start;
    vec3 momentum = vec3(0.0);
    uint num = 20;
    float displacement = 0.01;

    storm_factor = 0.0;
    calculate_sflow(pos, start, storm_factor);

    vec3 offset = vec3(0.0);

    for(uint i = 0; i < num; ++i) {
        pos += offset * 0.5;

        float sf = 0.0;
        vec3 turbulence = calculate_flow(pos, 0.01, vec3(0.2, 0.2, 1.0));
        vec3 belts = cross(normalize(pos), vec3(0.0, 0.0, 1.0))  * clamp((texture(noise_texture, vec3(0.0, 0.0, pos.z * 0.3 + 0.476)).r * 2.0 - 1.0) * 200.0, -1.0, 1.0);
        vec3 storms = calculate_sflow(pos, start, sf);
        //storms = vec3(0.0);

        offset = storms * sf + (turbulence + belts) * (1.0 - sf);
        offset = offset * displacement;

        pos += offset * 0.5;
    }


    return pos;
}

vec4 calculate_storm_flow(vec3 start, float time) {
    vec3 direction = vec3(1.0, 0.0, 0.0);
    vec2 size = vec2(0.14, 0.09);
    
    float ttx = texture(noise_texture, start / 0.33 + vec3(0.1, 0.5, 0.6)).r;
    float tty = texture(noise_texture, start / 0.33 + vec3(0.8, 0.1, 0.6)).r;
    float ttz = texture(noise_texture, start / 0.33 + vec3(0.2, 0.5, 0.9)).r;

    start += (vec3(ttx, tty, ttz) * 2.0 - 1.0) * 0.01;

    //

    vec2 rel_pos = start.yz;

    float r = length(rel_pos / size);

    float t = texture(noise_texture, start * vec3(1.0, 1.0, 3.0)).r;

    mat3 rot = rotateAxis(vec3(1.0, 0.0, 0.0), -((1.0 - r) + time * 0.25) * 7.0);

    vec3 p = (rot * vec3(0.0, rel_pos / size)) * vec3(0.0, size);
    

    return vec4(p, r);
}

void main() {
    vec4 cc = vec4(cs, 0.5, 1.0);
    cc = inv_proj * cc;
    cc /= cc.w;
    cc = inv_view * cc;

    vec3 ray = normalize(cc.xyz);
    vec3 origin = vec3(model * vec4(0.0, 0.0, 0.0, 1.0));
    
    float sphere_dist = dot(origin, ray);
    float len = length(ray * sphere_dist - origin);

    if(len > radius || sphere_dist < 0.0) discard;

    float t = sqrt(radius * radius - len * len);

    float surface_dist = sphere_dist - t;

    vec3 pos = ray * surface_dist - origin;

    //

    vec4 d = proj * (view * vec4((ray * surface_dist), 1.0));
    d /= d.w;
    gl_FragDepth = d.z;

    vec2 tex_coord;

    if(abs(pos.x) >= abs(pos.y) && abs(pos.x) >= abs(pos.z)) {
        vec3 square = pos / abs(pos.x);
        if(pos.x > 0.0) {
            mat3 inv_f = inverse(face_matrices[0]);
            square = inv_f * square;

            tex_coord = square.xy * 0.5 + 0.5;
            tex_coord = tex_coord / vec2(4, 3) + face_tex_coords[0];
        } else {
            mat3 inv_f = inverse(face_matrices[1]);
            square = inv_f * square;

            tex_coord = square.xy * 0.5 + 0.5;
            tex_coord = tex_coord / vec2(4, 3) + face_tex_coords[1];
        }
    } else if(abs(pos.y) > abs(pos.x) && abs(pos.y) >= abs(pos.z)) {
        vec3 square = pos / abs(pos.y);
        if(pos.y > 0.0) {
            mat3 inv_f = inverse(face_matrices[2]);
            square = inv_f * square;

            tex_coord = square.xy * 0.5 + 0.5;
            tex_coord = tex_coord / vec2(4, 3) + face_tex_coords[2];
        } else {
            mat3 inv_f = inverse(face_matrices[3]);
            square = inv_f * square;

            tex_coord = square.xy * 0.5 + 0.5;
            tex_coord = tex_coord / vec2(4, 3) + face_tex_coords[3];
        }
    } else if(abs(pos.z) > abs(pos.x) && abs(pos.z) > abs(pos.y)) {
        vec3 square = pos / abs(pos.z);
        if(pos.z > 0.0) {
            mat3 inv_f = inverse(face_matrices[4]);
            square = inv_f * square;

            tex_coord = square.xy * 0.5 + 0.5;
            tex_coord = tex_coord / vec2(4, 3) + face_tex_coords[4];
        } else {
            mat3 inv_f = inverse(face_matrices[5]);
            square = inv_f * square;

            tex_coord = square.xy * 0.5 + 0.5;
            tex_coord = tex_coord / vec2(4, 3) + face_tex_coords[5];
        }
    }

    vec3 normal = normalize(pos);

    frag_color.w = 1.0;

    vec3 norm = normal * 0.5 + 0.5;
    
    frag_color.xyz = vec3(0.75);//texture(cubemap, tex_coord).xyz * s;

    float tt = time;
    float period = 10.0;

    float t0 = mod(tt / period * 0.5, 1.0);
    float t1 = mod(tt / period * 0.5 + 0.5, 1.0);

    float sf0;
    float sf1;

    vec3 v0;
    vec3 v1;

    vec3 p0 = calculate_flow(normal, t0, v0, sf0);
    vec3 p1 = calculate_flow(normal, t1, v1, sf1);

    float m = abs(t0 * 2 - 1);

    float hue = 5.6;
    vec3 color0 = hsv(5.6, 0.6, 0.65);
    vec3 color1 = hsv(5.6, 0.1, 0.8);
    vec3 color2 = hsv(5.5, 0.7, 0.5);

    float col0 = texture(noise_texture, vec3(0.0, 0.0, p0.z * 0.5 + 0.253)).r + (texture(noise_texture, vec3(0.0, 0.0, p0.z * 10.0 + 0.253)).r - 0.5) * 0.33;
    float col1 = texture(noise_texture, vec3(0.0, 0.0, p1.z * 0.5 + 0.253)).r + (texture(noise_texture, vec3(0.0, 0.0, p1.z * 10.0 + 0.253)).r - 0.5) * 0.33;

    float f0 = log(sf0) / -0.5;
    float f1 = log(sf1) / -0.5;

    sf0 = smoothstep(0.5, 0.35, f0);
    sf1 = smoothstep(0.5, 0.35, f1);
    
    float colv0 = texture(noise_texture, vec3(0.0, 0.0, f0 * 4.0)).r;
    float colv1 = texture(noise_texture, vec3(0.0, 0.0, f1 * 4.0)).r;

    vec3 c0 = mix(color0, color1, clamp((col0 - 0.5) * 5.0 + 0.5, 0.0, 1.0));
    vec3 c1 = mix(color0, color1, clamp((col1 - 0.5) * 5.0 + 0.5, 0.0, 1.0));
    vec3 cv0 = mix(color0, color2, clamp((colv0 - 0.5) * 5.0 + 0.5, 0.0, 1.0));
    vec3 cv1 = mix(color0, color2, clamp((colv1 - 0.5) * 5.0 + 0.5, 0.0, 1.0));
    //

    float n = texture(noise_texture, v0 * 3.0 + vec3(0.5, 0.9, 0.12)).r * 2.0 - 1.0;
    float blend2 = sf0;
    blend2 = clamp(blend2, 0.0, 1.0);
    blend2 = clamp(blend2 + n * blend2, 0.0, 1.0);

    //c0 = mix(c0, color2, blend2 * 0.75);
    //c0 = mix(color2, c0, blend2);

    //
    
    n = texture(noise_texture, v1 * 3.0 + vec3(0.5, 0.9, 0.12)).r * 2.0 - 1.0;
    blend2 = sf1;
    blend2 = clamp(blend2, 0.0, 1.0);
    blend2 = clamp(blend2 + n * blend2, 0.0, 1.0);

    // FLAG
    // push the flow AWAY from the center of the storm, it's already rotating around the planet so this will cause it to arc around the storm

    //c1 = mix(c1, color2, blend2 * 0.75);
    //c1 = mix(c2, c1, blend);
    //c1 = mix(color2, c1, blend2);

    //

    vec3 c = c0;//mix(c0, c1, m);
    vec3 s = cv0;//mix(cv0, cv1, m);

    c = mix(c, s, mix(sf0, sf1, m));

    frag_color.xyz = c;
    frag_normal = vec4(norm, 1.0);
    frag_shading = vec4(norm, 1.0);
}