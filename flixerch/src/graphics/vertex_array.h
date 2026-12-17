#pragma once

#include <dlib/def.h>
#include "gpu_buffer.h"

#define VTX_ARR_MAX_ATTRIBS_COUNT 16

typedef enum VertexAttributeType {
    VTX_ATTRIB_TYPE_F32,
    VTX_ATTRIB_TYPE_I32,
    VTX_ATTRIB_TYPE_U32,
    VTX_ATTRIB_TYPE_U8,
    VTX_ATTRIB_TYPE_COUNT
} VertexAttributeType;

typedef struct VertexAttribute {
    VertexAttributeType type;
    u32 location;
    u8 count;
    u32 offset;
    b8 normalized;
} VertexAttribute;

typedef enum VertexArrayErr {
    VTX_ARR_ERR_NO_ERROR,
    VTX_ARR_ERR_EMPTY_BINDINGS,
    VTX_ARR_ERR_NULL_ARG,
    VTX_ARR_ERR_INVALID_VTX_ARR,
    VTX_ARR_ERR_COUNT
} VertexArrayErr;

#define VTX_ARR_OK VTX_ARR_ERR_NO_ERROR

typedef struct VertexBinding {
    GpuBuffer buffer;
    u32 stride;
    u32 divisor;
    const VertexAttribute* vertex_attributes;
    u32 attributes_count;
} VertexBinding;

typedef struct VertexArray { u32 ID; } VertexArray;

#define INVALID_VTX_ARR ((VertexArray){ 0 })

VertexArray vtx_arr_create_empty(void);
VertexArray vtx_arr_create(const VertexBinding* bindings, u32 bindings_count, GpuBuffer index_buffer);
void        vtx_arr_destroy(VertexArray* vtx_arr);
b8          vtx_arr_is_valid(VertexArray vtx_arr);
void        vtx_arr_bind(VertexArray vtx_arr);

VertexAttribute vtx_attrib(u32 location, u32 count, b8 normalized, u32 offset, VertexAttributeType type);

// VTX_ATTRIB(3, 4, U32, QuadInstance, fill)  ->  location 3, 4 x u32, at offsetof(QuadInstance, fill)
#define VTX_ATTRIB(location, count, T, _struct, member) \
    vtx_attrib(location, count, false, offsetof(_struct, member), VTX_ATTRIB_TYPE_ ## T)

// VTX_ATTRIB_NORMALIZED(3, 4, U32, QuadInstance, fill)  ->  location 3, 4 x u32, at offsetof(QuadInstance, fill), normalized
#define VTX_ATTRIB_NORMALIZED(location, count, T, _struct, member) \
    vtx_attrib(location, count, true, offsetof(_struct, member), VTX_ATTRIB_TYPE_ ## T)

VertexArrayErr vtx_arr_last_error(void);
void           vtx_arr_reset_error(void);
const char*    vtx_arr_err_to_str(VertexArrayErr err);

#define VTX_ARR_SUCCESS (vtx_arr_last_error() == VTX_ARR_OK)
#define VTX_ARR_LAST_ERR_STR vtx_arr_err_to_str(vtx_arr_last_error())
