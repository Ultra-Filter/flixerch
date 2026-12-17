#version 460 core

#define GRAD_MODE(grad) ((grad) & 3)
#define GRAD_TYPE(grad) (((grad) & ~3) & 28)

#define G_T_HORIZONTAL ((1) << 2)
#define G_T_VERTICAL   ((2) << 2)
#define G_T_RADIAL     ((3) << 2)
#define G_T_CONE       ((4) << 2)
#define G_T_DIAG_F     ((5) << 2)
#define G_T_DIAG_B     ((6) << 2)

#define G_M_LINEAR 1
#define G_M_EASE   2
#define G_M_CUBIC  3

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
    uvec2 framebuffer_size;
    float time_secs;
    float _pad;
};

in vec2 local_pos;
in flat uint instance_index;
in flat vec4[4] oklab_colors;
in flat int bg_cols_count;
in flat int bg_grad_type;
in flat int border_cols_count;
in flat int border_grad_type;
in flat int has_tex;

out vec4 frag_color;


vec3 oklab2srgb(vec3 c) {
    vec3 lms = mat3(1.0, 1.0, 1.0,
                    0.3963377774, -0.1055613458, -0.0894841775,
                    0.2158037573, -0.0638541728, -1.2914855480) * c;
    lms = lms * lms * lms;
    vec3 v = mat3( 4.0767416621, -1.2684380046, -0.0041960863,
                  -3.3077115913,  2.6097574011, -0.7034186147,
                   0.2309699292, -0.3413193965,  1.7076147010) * lms;
    v = clamp(v, 0.0, 1.0);
    return mix(v * 12.92, 1.055 * pow(v, vec3(1.0 / 2.4)) - 0.055, step(0.0031308, c));
}


float gradient(int type, vec2 uv) {
    vec2 p = uv - 0.5;
    switch (GRAD_TYPE(type)) {
        case G_T_HORIZONTAL: return uv.x;
        case G_T_VERTICAL:   return uv.y;
        case G_T_RADIAL:     return clamp(length(p), 0.0, 1.0);
        case G_T_CONE:       return atan(p.y, p.x) / 6.2831853 + 0.5;
        case G_T_DIAG_F:     return 0.5 * (uv.x + uv.y);
        case G_T_DIAG_B:     return 0.5 * (uv.x + 1.0 - uv.y);
        default:             return 1.0;
    }
}

void main()
{
    QuadInstance quad = quads[ instance_index ];
    vec2 uv =  2. * (local_pos) / (quad.rect.zw);
    vec4 decoded = vec4(
        oklab2srgb(oklab_colors[0].rgb),
        oklab_colors[0].a
    );
    float grad = gradient(bg_grad_type, uv);
    frag_color = decoded  * grad;
}

// // sRGB color -> premultiplied Oklab
// vec4 prepare(vec4 c) {
//     return vec4(linear2oklab(srgb2linear(c.rgb)) * c.a, c.a);
// }


// vec4 resolve(vec4 g, vec2 pixel) {
//     float a = clamp(g.a, 0.0, 1.0);
//     vec3 rgb = linear2srgb(oklab2linear(g.rgb / max(g.a, 1e-5)));
//     // dither to hide 8-bit banding
//     float noise = fract(52.9829189 * fract(dot(pixel, vec2(0.06711056, 0.00583715))));
//     // float noise = 0.;
//     return vec4(rgb + (noise - 0.5) / 255.0, a);
// }

// float gradT(int type, vec2 uv) {
//     vec2 p = uv - 0.5;
//     switch (GRAD_TYPE(type)) {
//         case G_T_HORIZONTAL: return uv.x;
//         case G_T_VERTICAL  : return uv.y;
//         case G_T_RADIAL    : return clamp(length(p) * 2.0, 0.0, 1.0);
//         case G_T_CONE      : return atan(p.y, p.x) / 6.2831853 + 0.5;
//         case G_T_DIAG_F    : return 0.5 * (uv.x + uv.y);
//         case G_T_DIAG_B    : return 0.5 * (uv.x + 1.0 - uv.y);
//             default        : return uv.x;
//     }
// }

// vec4 gradient(vec4 c[4], int n, int type, vec2 uv, float spread) {
//     if (n < 2 || type == 0) return c[0];

//     float fn = float(n);
//     float t = gradT(type, uv);
//     float x = mix(t * fn - 1., t * fn - 0.5, spread);
//     x = clamp(x, 0.0, fn - 1.);

//     int i = min(int(x), n - 2);
//     float f = x - float(i);
//     vec4 p0 = c[i], p1 = c[i + 1];
//     int mode = GRAD_MODE(type);

//     if (mode == G_M_LINEAR) return mix(p0, p1, f);
//     if (mode == G_M_EASE)   return mix(p0, p1, f * f * (3.0 - 2.0 * f));

//     vec4 m0 = i > 0     ? 0.5 * (p1 - c[i - 1]) : vec4(0.0);
//     vec4 m1 = i < n - 2 ? 0.5 * (c[i + 2] - p0) : vec4(0.0);
//     float f2 = f * f, f3 = f2 * f;

//     return (2.0*f3 - 3.0*f2 + 1.0) * p0 + (f3 - 2.0*f2 + f) * m0
//          + (-2.0*f3 + 3.0*f2)      * p1 + (f3 - f2)         * m1;
// }
