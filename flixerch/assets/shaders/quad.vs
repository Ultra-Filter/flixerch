#version 460 core

struct QuadInstance {
    vec4   rect;
    vec4   radii;
    uvec4  fill;
    uvec4  border;
    vec4   shadow;
    vec4   uv;
    vec4   clip;
    float  border_thickness;
    float  rotation;
    uint   flags;
    uint   shadow_color;
    uint   tint;
    float  expand;
    vec2   _pad;
};

layout (std430, binding = 0) readonly buffer Quads {
    QuadInstance quads[];
};

layout (std140, binding = 0) uniform FrameGlobals {
    uvec2 framebuffer_size; // 2 * u32
    float time_secs; // 1 * f32
    float _pad;
};

out vec2 local_pos;
out flat uint instance_index;
out flat vec4[4] oklab_colors;
out flat int bg_cols_count;
out flat int bg_grad_type;
out flat int border_cols_count;
out flat int border_grad_type; out flat int has_tex;

vec2 vertex_id_to_corner(int id)
{
    return vec2(float(id & 1), float(id >> 1));
}

vec2 apply_transform(vec2 corner, vec4 rec, float expand, float rotation) {

    vec2 v;
    float sina = sin(rotation);
    float cosa = cos(rotation);

    vec2 pos = corner * (rec.zw * 0.5 + expand);
    vec2 rtd = vec2(pos.x * cosa - pos.y * sina, pos.x * sina + pos.y * cosa);
    vec2 trs = rtd + rec.xy + rec.zw * 0.5;

    v.x = trs.x * 2.0 / float(framebuffer_size.x) - 1.0; 
    v.y = 1.0 - trs.y * 2.0 / float(framebuffer_size.y); 

    return v;
}

void decode_flags(in uint flags) {
    bg_grad_type      = int((flags & 0xF8000000)) >> 27;
    bg_cols_count     = int((flags & 0x07000000)) >> 24;
    border_grad_type  = int((flags & 0x00F80000)) >> 19;
    border_cols_count = int((flags & 0x00070000)) >> 16;
    has_tex           = int((flags >> 15) & 1u);
}

vec3 srgb2oklab(vec3 c) {
    vec3 lms = mat3(0.4122214708, 0.2119034982, 0.0883024619,
                    0.5363325363, 0.6806995451, 0.2817188376,
                    0.0514459929, 0.1073969566, 0.6299787005) * c;
    lms = pow(max(lms, 0.0), vec3(1.0 / 3.0));
    vec3 v = mat3(0.2104542553,  1.9779984951,  0.0259040371,
                0.7936177850, -2.4285922050,  0.7827717662,
               -0.0040720468,  0.4505937099, -0.8086757660) * lms;
    return mix( v / 12.92, pow( (v + 0.055) / 1.055, vec3(2.4)), step(0.04045, v));
}

void extract_colors(uvec4 cols) {
    vec4 c0 = unpackUnorm4x8(cols[0]);
    vec4 c1 = unpackUnorm4x8(cols[1]);
    vec4 c2 = unpackUnorm4x8(cols[2]);
    vec4 c3 = unpackUnorm4x8(cols[3]);
    oklab_colors = vec4[4](
        vec4(srgb2oklab(c0.rgb) * c0.a, c0.a),
        vec4(srgb2oklab(c1.rgb) * c1.a, c1.a),
        vec4(srgb2oklab(c2.rgb) * c2.a, c2.a),
        vec4(srgb2oklab(c3.rgb) * c3.a, c3.a)
    );
}

void main()
{
    QuadInstance quad = quads[gl_BaseInstance + gl_InstanceID];

    decode_flags(quad.flags);
    extract_colors(quad.fill);

    vec2 corner = vertex_id_to_corner(gl_VertexID);
    vec2 pos = apply_transform(2.0 * corner - 1.0, quad.rect, quad.expand, quad.rotation);

    local_pos = corner * (quad.rect.zw * 0.5 + quad.expand);
    instance_index = uint(gl_BaseInstance + gl_InstanceID);

    gl_Position = vec4(pos, 0.0, 1.0);
}
