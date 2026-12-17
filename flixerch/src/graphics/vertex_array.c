#include <glad.h>
#include "vertex_array.h"

static VertexArrayErr last_err = VTX_ARR_OK;

#define VTX_ATTRIB_TYPE_TO_GL(t) \
    ( \
        (t) == VTX_ATTRIB_TYPE_F32 ? GL_FLOAT         : \
        (t) == VTX_ATTRIB_TYPE_I32 ? GL_INT           : \
        (t) == VTX_ATTRIB_TYPE_U32 ? GL_UNSIGNED_INT  : \
        (t) == VTX_ATTRIB_TYPE_U8  ? GL_UNSIGNED_BYTE : \
        (ASSERT(false, "Unknown Vertex Attribute Type"), 0) \
    )

VertexArray vtx_arr_create_empty(void) 
{
    VertexArray va = INVALID_VTX_ARR;
    glCreateVertexArrays(1, &va.ID);
    return va;
}

VertexArray vtx_arr_create(const VertexBinding *bindings, u32 bindings_count, GpuBuffer index_buffer) {
    last_err = VTX_ARR_OK;

    if (!bindings || !bindings_count) {
        last_err = VTX_ARR_ERR_EMPTY_BINDINGS;
        return INVALID_VTX_ARR;
    }

    VertexArray va = INVALID_VTX_ARR;
    glCreateVertexArrays(1, &va.ID);

    for (u32 i = 0; i < bindings_count; i++) {
        VertexBinding vb = bindings[i];
        glVertexArrayVertexBuffer(va.ID, i, vb.buffer.ID, 0, vb.stride);
        glVertexArrayBindingDivisor(va.ID, i, vb.divisor);

        for (u32 j = 0; j < vb.attributes_count; j++) {
        ASSERT(gpu_buffer_is_valid(vb.buffer), "Binding Invlaid Vertex Buffer To Vertex Array");

        VertexAttribute attrib = vb.vertex_attributes[j];
        if (attrib.type == VTX_ATTRIB_TYPE_F32 || attrib.type == VTX_ATTRIB_TYPE_U8) {
            glVertexArrayAttribFormat(
                va.ID, 
                attrib.location, 
                attrib.count,
                VTX_ATTRIB_TYPE_TO_GL(attrib.type),
                attrib.normalized, 
                attrib.offset
            );
        } else {
            glVertexArrayAttribIFormat(
                va.ID, 
                attrib.location, 
                attrib.count,
                VTX_ATTRIB_TYPE_TO_GL(attrib.type),
                attrib.offset
            );
        }
        glVertexArrayAttribBinding(va.ID, attrib.location, i);
        glEnableVertexArrayAttrib(va.ID, attrib.location);
        }
    }

    glVertexArrayElementBuffer(va.ID, index_buffer.ID);
    return va;
}

void vtx_arr_destroy(VertexArray* vtx_arr)
{
    last_err = VTX_ARR_OK;

    if (!vtx_arr)
    {
        last_err = VTX_ARR_ERR_NULL_ARG;
        return;
    }
    VertexArray va = *vtx_arr;
    glDeleteVertexArrays(1, &va.ID);
    *vtx_arr = INVALID_VTX_ARR;
}

b8 vtx_arr_is_valid(VertexArray vtx_arr)
{
    return (b8)glIsVertexArray(vtx_arr.ID);
}

void vtx_arr_bind(VertexArray vtx_arr)
{
    last_err = VTX_ARR_OK;

    ASSERT(vtx_arr_is_valid(vtx_arr), "Vertex Array Is Not Valid");
    
    glBindVertexArray(vtx_arr.ID);
}

VertexAttribute vtx_attrib(u32 location, u32 count, b8 normalized, u32 offset, VertexAttributeType type)
{
    return (VertexAttribute){ 
        .count      = count,
        .location   = location,
        .normalized = normalized,
        .offset     = offset,
        .type       = type
    };
}

VertexArrayErr vtx_arr_last_error(void)
{
    return last_err;
}

void vtx_arr_reset_error(void)
{
    last_err = VTX_ARR_OK;
}

const char* vtx_arr_err_to_str(VertexArrayErr err)
{
    static const char* err_strings[ VTX_ARR_ERR_COUNT ] = {
        [ VTX_ARR_ERR_NO_ERROR ]        = "No Error",
        [ VTX_ARR_ERR_EMPTY_BINDINGS ]  = "Empty Bindings List",
        [ VTX_ARR_ERR_NULL_ARG ]        = "NULL Argument",
        [ VTX_ARR_ERR_INVALID_VTX_ARR ] = "Invalid Vertex Array"
    };
    if (err >= 0 && err < VTX_ARR_ERR_COUNT) return err_strings[ err ];
    return "Unknown Error";
}
