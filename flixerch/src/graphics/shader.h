#pragma once

#include <dlib/def.h>
#include <dlib/utils/str.h>
#include <dlib/math/math_def.h>
#include "color.h"

typedef u32 ShaderUniform;
#define INVALID_SHADER_UNIFORM ((ShaderUniform)(-1))

typedef enum ShaderStageType {
    SHADER_STAGE_UNKNOWN = 0,
    SHADER_STAGE_VERTEX,
    SHADER_STAGE_FRAGMENT,
    SHADER_STAGE_COUNT
} ShaderStageType;

typedef struct ShaderStage { 
    ShaderStageType type; 
    String source;
} ShaderStage;

typedef enum ShaderErr {
    SHADER_ERR_NO_ERROR,
    SHADER_ERR_INVALID_STAGE,
    SHADER_ERR_UNIFORM_DOES_NOT_EXIST,
    SHADER_ERR_NULL_UNIFORM_NAME,
    SHADER_ERR_NULL_STAGE_SOURCE,
    SHADER_ERR_NULL_SHADER,
    SHADER_ERR_INVALID_SHADER,
    SHADER_ERR_NO_STAGES,
    SHADER_ERR_COMPILATION_FAIL,
    SHADER_ERR_PROGRAM_LINKAGE_FAIL,
    SHADER_ERR_COUNT
} ShaderErr;

#define SHADER_OK SHADER_ERR_NO_ERROR

typedef struct Shader { u32 ID; } Shader;
#define INVALID_SHADER ((Shader){ 0 })

Shader shader_create(const ShaderStage* stages, u32 count);
Shader shader_create_vf(String vs, String fs);
void   shader_destroy(Shader* s);
b8     shader_is_valid(Shader s);
b8     shader_use(Shader s);
const char* shader_get_info_log(void);
ShaderStageType shader_get_last_failed_type(void);

ShaderUniform shader_uniform(Shader s, const char* name);
void          shader_set_uniform_f32(ShaderUniform uniform, f32 val);
void          shader_set_uniform_i32(ShaderUniform uniform, i32 val);
void          shader_set_uniform_vec2(ShaderUniform uniform, Vec2 val);
void          shader_set_uniform_vec3(ShaderUniform uniform, Vec3 val);
void          shader_set_uniform_vec4(ShaderUniform uniform, Vec4 val);
void          shader_set_uniform_uvec2(ShaderUniform uniform, UVec2 val);
void          shader_set_uniform_uvec3(ShaderUniform uniform, UVec3 val);
void          shader_set_uniform_uvec4(ShaderUniform uniform, UVec4 val);
void          shader_set_uniform_mat4x4(ShaderUniform uniform, Mat4x4 val);
void          shader_set_uniform_color(ShaderUniform uniform, Color val);

#define shader_set_uniform(uniform, val)   \
    _Generic((val),                        \
        f32: shader_set_uniform_f32,       \
        i32: shader_set_uniform_i32,       \
        Vec2: shader_set_uniform_vec2,     \
        Vec3: shader_set_uniform_vec3,     \
        Vec4: shader_set_uniform_vec4,     \
        UVec2: shader_set_uniform_uvec2,     \
        UVec3: shader_set_uniform_uvec3,     \
        UVec4: shader_set_uniform_uvec4,     \
        Mat4x4: shader_set_uniform_mat4x4, \
        Color: shader_set_uniform_color   \
    )(uniform, val)

ShaderErr   shader_last_error(void);
const char* shader_err_to_str(ShaderErr err);
void        shader_clear_error(void);

#define SHADER_SUCCESS (shader_last_error() == SHADER_OK)
#define SHADER_LAST_ERR_STR shader_err_to_str(shader_last_error())
