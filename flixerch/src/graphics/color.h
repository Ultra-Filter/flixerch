#pragma once

#include <dlib/def.h>

typedef enum GradientType {
    GRAD_TYPE_NONE = 0,

    /* Mode */
    G_M_LINEAR = 1,
    G_M_EASE   = 2,
    G_M_CUBIC  = 3,
    
    /* Type */
    G_T_HORIZONTAL = ((1UL) << 2),
    G_T_VERTICAL   = ((2UL) << 2),
    G_T_RADIAL     = ((3UL) << 2),
    G_T_CONE       = ((4UL) << 2),
    G_T_DIAG_F     = ((5UL) << 2),
    G_T_DIAG_B     = ((6UL) << 2),


    GRAD_TYPE_LINEAR_HORIZONTAL     = G_M_LINEAR | G_T_HORIZONTAL,
    GRAD_TYPE_LINEAR_VERTICAL       = G_M_LINEAR | G_T_VERTICAL,
    GRAD_TYPE_LINEAR_RADIAL         = G_M_LINEAR | G_T_RADIAL,
    GRAD_TYPE_LINEAR_CONE           = G_M_LINEAR | G_T_CONE,
    GRAD_TYPE_LINEAR_DIAG_FORWARD   = G_M_LINEAR | G_T_DIAG_F,
    GRAD_TYPE_LINEAR_DIAG_BACKWORD  = G_M_LINEAR | G_T_DIAG_B,
    
    GRAD_TYPE_CUBIC_HORIZONTAL      = G_M_CUBIC | G_T_HORIZONTAL,
    GRAD_TYPE_CUBIC_VERTICAL        = G_M_CUBIC | G_T_VERTICAL,
    GRAD_TYPE_CUBIC_RADIAL          = G_M_CUBIC | G_T_RADIAL,
    GRAD_TYPE_CUBIC_CONE            = G_M_CUBIC | G_T_CONE,
    GRAD_TYPE_CUBIC_DIAG_FORWARD    = G_M_CUBIC | G_T_DIAG_F,
    GRAD_TYPE_CUBIC_DIAG_BACKWORD   = G_M_CUBIC | G_T_DIAG_B,

    GRAD_TYPE_EASE_HORIZONTAL       = G_M_EASE | G_T_HORIZONTAL,
    GRAD_TYPE_EASE_VERTICAL         = G_M_EASE | G_T_VERTICAL,
    GRAD_TYPE_EASE_RADIAL           = G_M_EASE | G_T_RADIAL,
    GRAD_TYPE_EASE_CONE             = G_M_EASE | G_T_CONE,
    GRAD_TYPE_EASE_DIAG_FORWARD     = G_M_EASE | G_T_DIAG_F,
    GRAD_TYPE_EASE_DIAG_BACKWORD    = G_M_EASE | G_T_DIAG_B,
} GradientType;


typedef u32 Color;
typedef struct Colorf { f32 r,g,b,a; } Colorf;

Colorf color_to_colorf(Color c);

Color color_with_alpha(Color c, u8 a);
// Full opacity
Color rgb(u8 r, u8 g, u8 b);
Color rgba(u8 r, u8 g, u8 b, u8 a);

Color color_darker(Color c, u8 amount);
Color color_lighter(Color c, u8 amount);

Color color_set_red(Color c,u8 r);
Color color_set_green(Color c, u8 g);
Color color_set_blue(Color c, u8 b);
Color color_set_alpha(Color c, u8 a);

// hue in [0, 360], sat,val in [0.0F, 1.0F]
Color hsv(f32 hue, f32 sat, f32 val);

#define COLOR_TRANSPARENT                  ((Color)0x00000000) // rgba(0, 0, 0, 0)
#define COLOR_TAPESTRY                     ((Color)0xB16286FF) // rgb(177, 98, 134)
#define COLOR_MATTE_PINK                   ((Color)0xD3869BFF) // rgb(211, 134, 155)
#define COLOR_DARK_WEATHERED_TAUPE         ((Color)0x503145FF) // rgb(80, 49, 69)
#define COLOR_MAROON                       ((Color)0x800000FF) // rgb(128, 0, 0)
#define COLOR_DARK_RED                     ((Color)0x8B0000FF) // rgb(139, 0, 0)
#define COLOR_BROWN                        ((Color)0xA52A2AFF) // rgb(165, 42, 42)
#define COLOR_DARK_FURIOUS                 ((Color)0xFB4934FF) // rgb(251, 73, 52)
#define COLOR_DARK_EASTER_RED              ((Color)0xCC241DFF) // rgb(204, 36, 29)
#define COLOR_FIREBRICK                    ((Color)0xB22222FF) // rgb(178, 34, 34)
#define COLOR_CRIMSON                      ((Color)0xDC143CFF) // rgb(220, 20, 60)
#define COLOR_RED                          ((Color)0xFF0000FF) // rgb(255, 0, 0)
#define COLOR_TOMATO                       ((Color)0xFF6347FF) // rgb(255, 99, 71)
#define COLOR_CORAL                        ((Color)0xFF7F50FF) // rgb(255, 127, 80)
#define COLOR_INDIAN_RED                   ((Color)0xCD5C5CFF) // rgb(205, 92, 92)
#define COLOR_LIGHT_CORAL                  ((Color)0xF08080FF) // rgb(240, 128, 128)
#define COLOR_DARK_SALMON                  ((Color)0xE9967AFF) // rgb(233, 150, 122)
#define COLOR_SALMON                       ((Color)0xFA8072FF) // rgb(250, 128, 114)
#define COLOR_LIGHT_SALMON                 ((Color)0xFFA07AFF) // rgb(255, 160, 122)
#define COLOR_ORANGE_RED                   ((Color)0xFF4500FF) // rgb(255, 69, 0)
#define COLOR_DARK_ORANGE                  ((Color)0xFF8C00FF) // rgb(255, 140, 0)
#define COLOR_ORANGE                       ((Color)0xFFA500FF) // rgb(255, 165, 0)
#define COLOR_DARK_RED_STAGE               ((Color)0xD65D0EFF) // rgb(214, 93, 14)
#define COLOR_DARK_VIVID_TANGERINE         ((Color)0xFE8019FF) // rgb(254, 128, 25)
#define COLOR_DARK_VROYAL_ARABIAN          ((Color)0xD79921FF) // rgb(215, 153, 33)
#define COLOR_DARK_MANGO                   ((Color)0xFABD2FFF) // rgb(250, 189, 47)
#define COLOR_GOLD                         ((Color)0xFFD700FF) // rgb(255, 215, 0)
#define COLOR_DARK_GOLDEN_ROD              ((Color)0xB8860BFF) // rgb(184, 134, 11)
#define COLOR_GOLDEN_ROD                   ((Color)0xDAA520FF) // rgb(218, 165, 32)
#define COLOR_PALE_GOLDEN_ROD              ((Color)0xEEE8AAFF) // rgb(238, 232, 170)
#define COLOR_DARK_KHAKI                   ((Color)0xBDB76BFF) // rgb(189, 183, 107)
#define COLOR_KHAKI                        ((Color)0xF0E68CFF) // rgb(240, 230, 140)
#define COLOR_OLIVE                        ((Color)0x808000FF) // rgb(128, 128, 0)
#define COLOR_YELLOW                       ((Color)0xFFFF00FF) // rgb(255, 255, 0)
#define COLOR_VINTAGE_GOLD                 ((Color)0x98971AFF) // rgb(152, 151, 26)
#define COLOR_JUICY_OLIVE                  ((Color)0xB8BB26FF) // rgb(184, 187, 38)
#define COLOR_YELLOW_GREEN                 ((Color)0x9ACD32FF) // rgb(154, 205, 50)
#define COLOR_AVERY                        ((Color)0x8EC07CFF) // rgb(142, 192, 124)
#define COLOR_DARK_OLIVE_GREEN             ((Color)0x556B2FFF) // rgb(85, 107, 47)
#define COLOR_BRUSHED_GREEN                ((Color)0x689D6AFF) // rgb(104, 157, 106)
#define COLOR_OLIVE_DRAB                   ((Color)0x6B8E23FF) // rgb(107, 142, 35)
#define COLOR_LAWN_GREEN                   ((Color)0x7CFC00FF) // rgb(124, 252, 0)
#define COLOR_CHARTREUSE                   ((Color)0x7FFF00FF) // rgb(127, 255, 0)
#define COLOR_GREEN_YELLOW                 ((Color)0xADFF2FFF) // rgb(173, 255, 47)
#define COLOR_DARK_GREEN                   ((Color)0x6400FFFF) // rgb(0, 100, 0)
#define COLOR_GREEN                        ((Color)0x80FF00FF) // rgb(0, 128, 0)
#define COLOR_FOREST_GREEN                 ((Color)0x228B22FF) // rgb(34, 139, 34)
#define COLOR_LIME                         ((Color)0xFF00FFFF) // rgb(0, 255, 0)
#define COLOR_LIME_GREEN                   ((Color)0x32CD32FF) // rgb(50, 205, 50)
#define COLOR_LIGHT_GREEN                  ((Color)0x90EE90FF) // rgb(144, 238, 144)
#define COLOR_PALE_GREEN                   ((Color)0x98FB98FF) // rgb(152, 251, 152)
#define COLOR_DARK_SEA_GREEN               ((Color)0x8FBC8FFF) // rgb(143, 188, 143)
#define COLOR_MEDIUM_SPRING_GREEN          ((Color)0xFA9AFFFF) // rgb(0, 250, 154)
#define COLOR_SPRING_GREEN                 ((Color)0xFF7FFFFF) // rgb(0, 255, 127)
#define COLOR_SEA_GREEN                    ((Color)0x2E8B57FF) // rgb(46, 139, 87)
#define COLOR_MEDIUM_AQUA_MARINE           ((Color)0x66CD00FF) // rgb(102, 205, 0)
#define COLOR_MEDIUM_SEA_GREEN             ((Color)0x3CB371FF) // rgb(60, 179, 113)
#define COLOR_LIGHT_SEA_GREEN              ((Color)0x20B2AAFF) // rgb(32, 178, 170)
#define COLOR_DARK_SLATE_GRAY              ((Color)0x2F4F4FFF) // rgb(47, 79, 79)
#define COLOR_TEAL                         ((Color)0x8080FFFF) // rgb(0, 128, 128)
#define COLOR_DARK_CYAN                    ((Color)0x8B8BFFFF) // rgb(0, 139, 139)
#define COLOR_AQUA                         ((Color)0xFFFFFFFF) // rgb(0, 255, 255)
#define COLOR_CYAN                         ((Color)0xFFFFFFFF) // rgb(0, 255, 255)
#define COLOR_LIGHT_CYAN                   ((Color)0xE0FFFFFF) // rgb(224, 255, 255)
#define COLOR_DARK_TURQUOISE               ((Color)0xCED1FFFF) // rgb(0, 206, 209)
#define COLOR_SMALT_BLUE                   ((Color)0x458588FF) // rgb(69, 133, 136)
#define COLOR_NEUTRAL_MINT                 ((Color)0x83A598FF) // rgb(131, 165, 152)
#define COLOR_TURQUOISE                    ((Color)0x40E0D0FF) // rgb(64, 224, 208)
#define COLOR_MEDIUM_TURQUOISE             ((Color)0x48D1CCFF) // rgb(72, 209, 204)
#define COLOR_PALE_TURQUOISE               ((Color)0xAFEEEEFF) // rgb(175, 238, 238)
#define COLOR_AQUA_MARINE                  ((Color)0x7FFFD4FF) // rgb(127, 255, 212)
#define COLOR_POWDER_BLUE                  ((Color)0xB0E0E6FF) // rgb(176, 224, 230)
#define COLOR_CADET_BLUE                   ((Color)0x5F9EA0FF) // rgb(95, 158, 160)
#define COLOR_STEEL_BLUE                   ((Color)0x4682B4FF) // rgb(70, 130, 180)
#define COLOR_CORN_FLOWER_BLUE             ((Color)0x6495EDFF) // rgb(100, 149, 237)
#define COLOR_DEEP_SKY_BLUE                ((Color)0xBFFFFFFF) // rgb(0, 191, 255)
#define COLOR_DODGER_BLUE                  ((Color)0x1E90FFFF) // rgb(30, 144, 255)
#define COLOR_LIGHT_BLUE                   ((Color)0xADD8E6FF) // rgb(173, 216, 230)
#define COLOR_SKY_BLUE                     ((Color)0x87CEEBFF) // rgb(135, 206, 235)
#define COLOR_LIGHT_SKY_BLUE               ((Color)0x87CEFAFF) // rgb(135, 206, 250)
#define COLOR_MIDNIGHT_BLUE                ((Color)0x191970FF) // rgb(25, 25, 112)
#define COLOR_NAVY                         ((Color)0x80FFFFFF) // rgb(0, 0, 128)
#define COLOR_DARK_BLUE                    ((Color)0x8BFFFFFF) // rgb(0, 0, 139)
#define COLOR_MEDIUM_BLUE                  ((Color)0xCDFFFFFF) // rgb(0, 0, 205)
#define COLOR_BLUE                         ((Color)0x0000FFFF) // rgb(0, 0, 255)
#define COLOR_ROYAL_BLUE                   ((Color)0x4169E1FF) // rgb(65, 105, 225)
#define COLOR_BLUE_VIOLET                  ((Color)0x8A2BE2FF) // rgb(138, 43, 226)
#define COLOR_INDIGO                       ((Color)0x4B0082FF) // rgb(75, 0, 130)
#define COLOR_DARK_SLATE_BLUE              ((Color)0x483D8BFF) // rgb(72, 61, 139)
#define COLOR_SLATE_BLUE                   ((Color)0x6A5ACDFF) // rgb(106, 90, 205)
#define COLOR_MEDIUM_SLATE_BLUE            ((Color)0x7B68EEFF) // rgb(123, 104, 238)
#define COLOR_MEDIUM_PURPLE                ((Color)0x9370DBFF) // rgb(147, 112, 219)
#define COLOR_DARK_MAGENTA                 ((Color)0x8B008BFF) // rgb(139, 0, 139)
#define COLOR_DARK_VIOLET                  ((Color)0x9400D3FF) // rgb(148, 0, 211)
#define COLOR_DARK_ORCHID                  ((Color)0x9932CCFF) // rgb(153, 50, 204)
#define COLOR_MEDIUM_ORCHID                ((Color)0xBA55D3FF) // rgb(186, 85, 211)
#define COLOR_PURPLE                       ((Color)0x800080FF) // rgb(128, 0, 128)
#define COLOR_THISTLE                      ((Color)0xD8BFD8FF) // rgb(216, 191, 216)
#define COLOR_PLUM                         ((Color)0xDDA0DDFF) // rgb(221, 160, 221)
#define COLOR_VIOLET                       ((Color)0xEE82EEFF) // rgb(238, 130, 238)
#define COLOR_MAGENTA_FUCHSIA              ((Color)0xFF00FFFF) // rgb(255, 0, 255)
#define COLOR_ORCHID                       ((Color)0xDA70D6FF) // rgb(218, 112, 214)
#define COLOR_MEDIUM_VIOLET_RED            ((Color)0xC71585FF) // rgb(199, 21, 133)
#define COLOR_PALE_VIOLET_RED              ((Color)0xDB7093FF) // rgb(219, 112, 147)
#define COLOR_DEEP_PINK                    ((Color)0xFF1493FF) // rgb(255, 20, 147)
#define COLOR_HOT_PINK                     ((Color)0xFF69B4FF) // rgb(255, 105, 180)
#define COLOR_LIGHT_PINK                   ((Color)0xFFB6C1FF) // rgb(255, 182, 193)
#define COLOR_PINK                         ((Color)0xFFC0CBFF) // rgb(255, 192, 203)
#define COLOR_BEIGE                        ((Color)0xF5F5DCFF) // rgb(245, 245, 220)
#define COLOR_BISQUE                       ((Color)0xFFE4C4FF) // rgb(255, 228, 196)
#define COLOR_BLANCHED_ALMOND              ((Color)0xFFEBCDFF) // rgb(255, 235, 205)
#define COLOR_WHEAT                        ((Color)0xF5DEB3FF) // rgb(245, 222, 179)
#define COLOR_CORN_SILK                    ((Color)0xFFF8DCFF) // rgb(255, 248, 220)
#define COLOR_LEMON_CHIFFON                ((Color)0xFFFACDFF) // rgb(255, 250, 205)
#define COLOR_LIGHT_GOLDEN_ROD_YELLOW      ((Color)0xFAFAD2FF) // rgb(250, 250, 210)
#define COLOR_LIGHT_YELLOW                 ((Color)0xFFFFE0FF) // rgb(255, 255, 224)
#define COLOR_SADDLE_BROWN                 ((Color)0x8B4513FF) // rgb(139, 69, 19)
#define COLOR_SIENNA                       ((Color)0xA0522DFF) // rgb(160, 82, 45)
#define COLOR_CHOCOLATE                    ((Color)0xD2691EFF) // rgb(210, 105, 30)
#define COLOR_PERU                         ((Color)0xCD853FFF) // rgb(205, 133, 63)
#define COLOR_SANDY_BROWN                  ((Color)0xF4A460FF) // rgb(244, 164, 96)
#define COLOR_BURLY_WOOD                   ((Color)0xDEB887FF) // rgb(222, 184, 135)
#define COLOR_TAN                          ((Color)0xD2B48CFF) // rgb(210, 180, 140)
#define COLOR_ROSY_BROWN                   ((Color)0xBC8F8FFF) // rgb(188, 143, 143)
#define COLOR_MOCCASIN                     ((Color)0xFFE4B5FF) // rgb(255, 228, 181)
#define COLOR_NAVAJO_WHITE                 ((Color)0xFFDEADFF) // rgb(255, 222, 173)
#define COLOR_PEACH_PUFF                   ((Color)0xFFDAB9FF) // rgb(255, 218, 185)
#define COLOR_STYGIAN                      ((Color)0x1D2021FF) // rgb(29, 32, 33)
#define COLOR_OLD_BLACK                    ((Color)0x282828FF) // rgb(40, 40, 40)
#define COLOR_PEARL_BLACK                  ((Color)0x32302FFF) // rgb(50, 48, 47)
#define COLOR_DARK_SMOKY_CHARCOAL          ((Color)0x3C3836FF) // rgb(60, 56, 54)
#define COLOR_DARK_DEEP_TAUPE              ((Color)0x665C54FF) // rgb(102, 92, 84)
#define COLOR_DARK_SANDSTONE               ((Color)0x7C6F64FF) // rgb(124, 111, 100)
#define COLOR_DIM_GRAY_DIM_GREY            ((Color)0x696969FF) // rgb(105, 105, 105)
#define COLOR_GRAY_GREY                    ((Color)0x808080FF) // rgb(128, 128, 128)
#define COLOR_SLATE_GRAY                   ((Color)0x708090FF) // rgb(112, 128, 144)
#define COLOR_DARK_STONEWALL               ((Color)0x928374FF) // rgb(146, 131, 116)
#define COLOR_DARK_MILITARY_TAN            ((Color)0xA89984FF) // rgb(168, 153, 132)
#define COLOR_DARK_NATURAL_JUTE            ((Color)0xBDAE93FF) // rgb(189, 174, 147)
#define COLOR_DARK_PALE_BROWN              ((Color)0xD5C4A1FF) // rgb(213, 196, 161)
#define COLOR_DARK_CHAMOIS                 ((Color)0xEBDBB2FF) // rgb(235, 219, 178)
#define COLOR_DARK_BEESWAX                 ((Color)0xFBF1C7FF) // rgb(251, 241, 199)
#define COLOR_ANTIQUE_WHITE                ((Color)0xFAEBD7FF) // rgb(250, 235, 215)
#define COLOR_MISTY_ROSE                   ((Color)0xFFE4E1FF) // rgb(255, 228, 225)
#define COLOR_LAVENDER_BLUSH               ((Color)0xFFF0F5FF) // rgb(255, 240, 245)
#define COLOR_LINEN                        ((Color)0xFAF0E6FF) // rgb(250, 240, 230)
#define COLOR_OLD_LACE                     ((Color)0xFDF5E6FF) // rgb(253, 245, 230)
#define COLOR_PAPAYA_WHIP                  ((Color)0xFFEFD5FF) // rgb(255, 239, 213)
#define COLOR_SEA_SHELL                    ((Color)0xFFF5EEFF) // rgb(255, 245, 238)
#define COLOR_MINT_CREAM                   ((Color)0xF5FFFAFF) // rgb(245, 255, 250)
#define COLOR_LIGHT_SLATE_GRAY             ((Color)0x778899FF) // rgb(119, 136, 153)
#define COLOR_LIGHT_STEEL_BLUE             ((Color)0xB0C4DEFF) // rgb(176, 196, 222)
#define COLOR_LAVENDER                     ((Color)0xE6E6FAFF) // rgb(230, 230, 250)
#define COLOR_FLORAL_WHITE                 ((Color)0xFFFAF0FF) // rgb(255, 250, 240)
#define COLOR_ALICE_BLUE                   ((Color)0xF0F8FFFF) // rgb(240, 248, 255)
#define COLOR_GHOST_WHITE                  ((Color)0xF8F8FFFF) // rgb(248, 248, 255)
#define COLOR_HONEYDEW                     ((Color)0xF0FFF0FF) // rgb(240, 255, 240)
#define COLOR_IVORY                        ((Color)0xFFFFF0FF) // rgb(255, 255, 240)
#define COLOR_AZURE                        ((Color)0xF0FFFFFF) // rgb(240, 255, 255)
#define COLOR_SNOW                         ((Color)0xFFFAFAFF) // rgb(255, 250, 250)
#define COLOR_DARK_GRAY_DARK_GREY          ((Color)0xA9A9A9FF) // rgb(169, 169, 169)
#define COLOR_SILVER                       ((Color)0xC0C0C0FF) // rgb(192, 192, 192)
#define COLOR_LIGHT_GRAY_LIGHT_GREY        ((Color)0xD3D3D3FF) // rgb(211, 211, 211)
#define COLOR_GAINSBORO                    ((Color)0xDCDCDCFF) // rgb(220, 220, 220)
#define COLOR_WHITE_SMOKE                  ((Color)0xF5F5F5FF) // rgb(245, 245, 245)
#define COLOR_WHITE                        ((Color)0xFFFFFFFF) // rgb(255, 255, 255)
#define COLOR_BLACK                        ((Color)0x000000FF) // rgb(0, 0, 0)
