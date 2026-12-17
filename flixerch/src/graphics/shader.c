#include <glad.h>
#include <string.h>
#include "graphics/shader.h"

#define SHADER_INFO_LOG_SIZE KB(1)
#define SHADER_STAGE_TO_GL_ENUM(s) \
    ((s) == SHADER_STAGE_VERTEX ? GL_VERTEX_SHADER : \
    (s) == SHADER_STAGE_FRAGMENT ? GL_FRAGMENT_SHADER : \
    (assert(0 && "Not Recognized Shader Satge"), 0))

#define SHADER_ERR_RESERT ctx.last_err = SHADER_OK

static struct ShaderContext {
    ShaderErr last_err;
    char info_log[ SHADER_INFO_LOG_SIZE ];
    ShaderStageType last_failed_type;
} ctx;

static b8 compile_shader_stage(ShaderStageType stage_type, String src, GLuint* out)
{
    GLenum stage = SHADER_STAGE_TO_GL_ENUM(stage_type);
    const char* const* s = &src.bytes;
    GLint l = src.len;

    u32 o = glCreateShader(stage);
    glShaderSource(o, 1, s, &l);
    glCompileShader(o);

    GLint succ = GL_TRUE;
    glGetShaderiv(o, GL_COMPILE_STATUS, &succ);

    if (!succ)
    {
        glGetShaderInfoLog(o, SHADER_INFO_LOG_SIZE, NULL, ctx.info_log);
        glDeleteShader(o);
        ctx.last_failed_type = stage_type;
        return false;
    }

    *out = o;
    return true;
}

Shader shader_create(const ShaderStage *stages, u32 count)
{
    SHADER_ERR_RESERT;
    ctx.last_failed_type = SHADER_STAGE_UNKNOWN;

    if (!stages || !count)
    {
        ctx.last_err = SHADER_ERR_NO_STAGES;
        return INVALID_SHADER;
    }

    memset(ctx.info_log, 0, SHADER_INFO_LOG_SIZE);

    u32 p = glCreateProgram();

    for (u32 i = 0; i < count; i++)
    {
        if (!stages[i].source.bytes || !stages[i].source.len)
        {
            ctx.last_err = SHADER_ERR_NULL_STAGE_SOURCE;
            glDeleteProgram(p);
            return INVALID_SHADER;
        }
        
        if (stages[i].type < 0 || stages[i].type >= SHADER_STAGE_COUNT)
        {
            ctx.last_err = SHADER_ERR_INVALID_STAGE;
            glDeleteProgram(p);
            return INVALID_SHADER;
        }

        GLuint shader;
        b8 succ = compile_shader_stage(stages[i].type, stages[i].source, &shader);
        if (!succ)
        {
            ctx.last_err = SHADER_ERR_COMPILATION_FAIL;
            glDeleteProgram(p);
            return INVALID_SHADER;
        }
        glAttachShader(p, shader);
        glDeleteShader(shader);
    }
    
    glLinkProgram(p);
    GLint succ = GL_TRUE;
    glGetProgramiv(p, GL_LINK_STATUS, &succ);
    if (!succ)
    {
        ctx.last_err = SHADER_ERR_PROGRAM_LINKAGE_FAIL;
        glGetProgramInfoLog(p, SHADER_INFO_LOG_SIZE, NULL, ctx.info_log);
        glDeleteProgram(p);
        return INVALID_SHADER;
    }

    return (Shader){ .ID = p };
}

const char * shader_get_info_log(void) { 
    return ctx.info_log;
}

ShaderStageType shader_get_last_failed_type(void) { return ctx.last_failed_type; }

Shader shader_create_vf(String vs, String fs)
{
    SHADER_ERR_RESERT;

    if (!vs.bytes || !vs.len || !fs.bytes || !fs.len)
    {
        ctx.last_err = SHADER_ERR_NULL_STAGE_SOURCE;
        return INVALID_SHADER;
    }

    ShaderStage stages [ 2 ] = {
        { .source = vs, .type = SHADER_STAGE_VERTEX },
        { .source = fs, .type = SHADER_STAGE_FRAGMENT }
    };

    return shader_create(stages, 2);
}

void shader_destroy(Shader* s)
{
    SHADER_ERR_RESERT;

    if (!s)
    {
        ctx.last_err = SHADER_ERR_NULL_SHADER;
        return;
    }

    glDeleteProgram(s->ID);
    s->ID = 0;
}
b8 shader_is_valid(Shader s)
{
    return (b8)glIsProgram(s.ID);
}

b8 shader_use(Shader s)
{
    SHADER_ERR_RESERT;
    if (shader_is_valid(s))
    {
        glUseProgram(s.ID);
        return true;
    }
    ctx.last_err = SHADER_ERR_INVALID_SHADER;
    return false;
}

ShaderUniform shader_uniform(Shader s, const char* name) {
    if (!shader_is_valid(s)) {
        ctx.last_err = SHADER_ERR_INVALID_SHADER;
        return INVALID_SHADER_UNIFORM;
    }
    if (!name)
    {
        ctx.last_err = SHADER_ERR_NULL_UNIFORM_NAME;
        return INVALID_SHADER_UNIFORM;
    }

    GLint loc = glGetUniformLocation(s.ID, name);
    if (loc < 0)
    {
        ctx.last_err = SHADER_ERR_UNIFORM_DOES_NOT_EXIST;
        return INVALID_SHADER_UNIFORM;
    }

    return (ShaderUniform)loc;
}

void shader_set_uniform_f32(ShaderUniform uniform, f32 val){ 
    if (uniform == INVALID_SHADER_UNIFORM)
    {
        ctx.last_err = SHADER_ERR_UNIFORM_DOES_NOT_EXIST;
        return;
    }
    glUniform1f((GLint)uniform, val);
}

void shader_set_uniform_i32(ShaderUniform uniform, i32 val){ 
    if (uniform == INVALID_SHADER_UNIFORM)
    {
        ctx.last_err = SHADER_ERR_UNIFORM_DOES_NOT_EXIST;
        return;
    }
    glUniform1i((GLint)uniform, val);
}

void shader_set_uniform_vec2(ShaderUniform uniform, Vec2 val){ 
    if (uniform == INVALID_SHADER_UNIFORM)
    {
        ctx.last_err = SHADER_ERR_UNIFORM_DOES_NOT_EXIST;
        return;
    }
    glUniform2f((GLint)uniform, val.x, val.y);
}

void shader_set_uniform_vec3(ShaderUniform uniform, Vec3 val){ 
    if (uniform == INVALID_SHADER_UNIFORM)
    {
        ctx.last_err = SHADER_ERR_UNIFORM_DOES_NOT_EXIST;
        return;
    }
    glUniform3f((GLint)uniform, val.x, val.y, val.z);    
}

void shader_set_uniform_vec4(ShaderUniform uniform, Vec4 val){ 
    if (uniform == INVALID_SHADER_UNIFORM)
    {
        ctx.last_err = SHADER_ERR_UNIFORM_DOES_NOT_EXIST;
        return;
    }
    glUniform4f((GLint)uniform, val.x, val.y, val.z, val.w);    
}


void shader_set_uniform_uvec2(ShaderUniform uniform, UVec2 val)
{
    if (uniform == INVALID_SHADER_UNIFORM)
    {
        ctx.last_err = SHADER_ERR_UNIFORM_DOES_NOT_EXIST;
        return;
    }
    glUniform2ui((GLuint)uniform, val.x, val.y);    
}

void shader_set_uniform_uvec3(ShaderUniform uniform, UVec3 val)
{
    if (uniform == INVALID_SHADER_UNIFORM)
    {
        ctx.last_err = SHADER_ERR_UNIFORM_DOES_NOT_EXIST;
        return;
    }
    glUniform3ui((GLuint)uniform, val.x, val.y, val.z);
}

void shader_set_uniform_uvec4(ShaderUniform uniform, UVec4 val)
{
    if (uniform == INVALID_SHADER_UNIFORM)
    {
        ctx.last_err = SHADER_ERR_UNIFORM_DOES_NOT_EXIST;
        return;
    }
    glUniform4ui((GLuint)uniform, val.x, val.y, val.z, val.w);
}

void shader_set_uniform_mat4x4(ShaderUniform uniform, Mat4x4 val){ 
    if (uniform == INVALID_SHADER_UNIFORM)
    {
        ctx.last_err = SHADER_ERR_UNIFORM_DOES_NOT_EXIST;
        return;
    }
    glUniformMatrix4fv((GLint)uniform, 1, GL_FALSE, (const GLfloat*)val.arr);
}

void shader_set_uniform_color(ShaderUniform uniform, Color val){
    if (uniform == INVALID_SHADER_UNIFORM)
    {
        ctx.last_err = SHADER_ERR_UNIFORM_DOES_NOT_EXIST;
        return;
    }
    Colorf c = color_to_colorf(val);
    glUniform4f((GLint)uniform, c.r, c.g, c.b, c.a);
}

ShaderErr   shader_last_error(void){ 
    return ctx.last_err; 
}

void shader_clear_error(void){ 
    ctx.last_err = SHADER_OK; 
}

const char* shader_err_to_str(ShaderErr err)
{
    static const char* err_strings[ SHADER_ERR_COUNT ] = {
        [ SHADER_ERR_NO_ERROR ] = "No Error",
        [ SHADER_ERR_INVALID_STAGE ] = "Invalid Shader Stage",
        [ SHADER_ERR_UNIFORM_DOES_NOT_EXIST ] = "Uniform Does Not Exist",
        [ SHADER_ERR_NULL_UNIFORM_NAME ] = "NULL Uniform Name",
        [ SHADER_ERR_NULL_STAGE_SOURCE ] = "NULL Shader Source",
        [ SHADER_ERR_NULL_SHADER ] = "NULL Shader Pointer",
        [ SHADER_ERR_INVALID_SHADER ] = "Invalid Shader",
        [ SHADER_ERR_NO_STAGES ] = "Stages Array Is NULL Or Empty",
        [ SHADER_ERR_COMPILATION_FAIL ] = "Compilation Of Shader Stage Failed (See shader_get_info_log())",
        [ SHADER_ERR_PROGRAM_LINKAGE_FAIL ] = "Program Linkage Failed (See shader_get_info_log())"
    };
    if (err >= 0 && err < SHADER_ERR_COUNT) return err_strings[ err ];
    return "Unknown Error";
}
