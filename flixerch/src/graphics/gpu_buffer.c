#include "gpu_buffer.h"
#include <glad.h>
#include <dlib/utils/logger.h>

#define GPU_BUFFER_USAGE_TO_GL_USAGE(u) \
    ( (u) == GPU_BUFFER_USAGE_STATIC  ? GL_STATIC_DRAW  : \
      (u) == GPU_BUFFER_USAGE_DYNAMIC ? GL_DYNAMIC_DRAW : \
                                        GL_STREAM_DRAW)
#define GPU_BUFFER_RESET_ERR last_err = GPU_BUFFER_OK
static GpuBufferErr last_err = GPU_BUFFER_OK;

GpuBuffer gpu_buffer_create(GpuBufferUsage usage, u64 capacity, const void* initial_data, u64 initial_size)
{
    GPU_BUFFER_RESET_ERR;
    ASSERT(initial_size <= capacity, "Initial Size Cannot Be Greater Then Capacity");
    if (initial_size > capacity) return INVALID_GPU_BUFFER;
    ASSERT(capacity > 0, "Capacity Cannot Be Zero In A Fixed Size Buffer");
    if (capacity == 0) return INVALID_GPU_BUFFER;

    GpuBuffer buffer = {
        .ID       = 0,
        .capacity = capacity,
        .usage    = usage
    };

    glCreateBuffers(1, &buffer.ID);

    glNamedBufferData(buffer.ID, capacity, NULL, GPU_BUFFER_USAGE_TO_GL_USAGE(usage));
    if (initial_data)
    {
        glNamedBufferSubData(buffer.ID, 0, initial_size, initial_data);
    }


    return buffer;
}

void gpu_buffer_destroy(GpuBuffer* buffer)
{
    GPU_BUFFER_RESET_ERR;
    if (!buffer)
    {
        last_err = GPU_BUFFER_ERR_NULL_ARG;
        return;
    }

    glDeleteBuffers(1, &((*buffer).ID));

    *buffer = INVALID_GPU_BUFFER;
}

b8 gpu_buffer_is_valid(GpuBuffer buffer)
{
    return (b8)glIsBuffer(buffer.ID);
}

void gpu_buffer_bind_base(GpuBuffer buffer, GpuBufferBaseTarget target, u32 binding_point)
{
    if (target == GPU_BUFFER_BASE_TARGET_UNIFORM)
    {
        glBindBufferBase(GL_UNIFORM_BUFFER, binding_point, buffer.ID);
    }
    else if (target == GPU_BUFFER_BASE_TARGET_STORAGE)
    {
        glBindBufferBase(GL_SHADER_STORAGE_BUFFER, binding_point, buffer.ID);
    }
}

void gpu_buffer_orphan(GpuBuffer buffer)
{
    if (buffer.usage == GPU_BUFFER_USAGE_STREAM)
    {
        glInvalidateBufferData(buffer.ID);
    }
}

void gpu_buffer_upload(GpuBuffer * buffer, const void* data, u64 size)
{
    GPU_BUFFER_RESET_ERR;

    if (!buffer)
    {
        last_err = GPU_BUFFER_ERR_NULL_ARG;
        return;
    }
    
    if (!data)
    {
        last_err = GPU_BUFFER_ERR_NULL_ARG;
        return;
    }
    
    GpuBuffer b = *buffer;
    
    if (b.capacity < size)
    {
        last_err = GPU_BUFFER_ERR_FULL;
        return;
    }

    if (b.usage != GPU_BUFFER_USAGE_STREAM)
    {
        glNamedBufferSubData(b.ID, 0, size, data);
    }
    else {
        glInvalidateBufferData(b.ID);
        glNamedBufferSubData(b.ID, 0, size, data);
    }
}

void gpu_buffer_update(GpuBuffer* buffer, u64 offset, const void* data, u64 size)
{
    GPU_BUFFER_RESET_ERR;

    if (!buffer)
    {
        last_err = GPU_BUFFER_ERR_NULL_ARG;
        return;
    }

    if (!data)
    {
        last_err = GPU_BUFFER_ERR_NULL_ARG;
        return;
    }

    GpuBuffer b = *buffer;

    ASSERT (gpu_buffer_is_valid(b), "GPU Buffer Invalid");

    if (b.capacity < size + offset)
    {
        last_err = GPU_BUFFER_ERR_FULL;
        return;
    }

    glNamedBufferSubData(b.ID, offset, size, data);

}

GpuBufferErr gpu_buffer_last_error(void)
{
    return last_err;
}

void gpu_buffer_clear_error(void)
{
    GPU_BUFFER_RESET_ERR;
}
const char*  gpu_buffer_err_to_str(GpuBufferErr err)
{
    static const char* err_strings [ GPU_BUFFER_ERR_COUNT ] =
    {
        [ GPU_BUFFER_ERR_NO_ERROR ] = "No Error",
        [ GPU_BUFFER_ERR_FULL ] = "GPU Buffer Is Full",
        [ GPU_BUFFER_ERR_NULL_ARG ] = "NULL Argument",
        [ GPU_BUFFER_ERR_INVALID_BUFFER ] = "Invalid GPU Buffer"
    };

    if (err >= 0 && err < GPU_BUFFER_ERR_COUNT) return err_strings[ err ];
    return "Unknown Error";
}
