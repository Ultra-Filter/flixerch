#pragma once

#include <dlib/def.h>

typedef enum GpuBufferBaseTarget {
    GPU_BUFFER_BASE_TARGET_NONE = 0,
    GPU_BUFFER_BASE_TARGET_STORAGE,
    GPU_BUFFER_BASE_TARGET_UNIFORM,
    GPU_BUFFER_BASE_TARGET_COUNT
} GpuBufferBaseTarget;

typedef enum GpuBufferErr {
    GPU_BUFFER_ERR_NO_ERROR,
    GPU_BUFFER_ERR_FULL,
    GPU_BUFFER_ERR_NULL_ARG,
    GPU_BUFFER_ERR_INVALID_BUFFER,
    GPU_BUFFER_ERR_COUNT
} GpuBufferErr;

#define GPU_BUFFER_OK GPU_BUFFER_ERR_NO_ERROR

typedef enum GpuBufferUsage {
    GPU_BUFFER_USAGE_STATIC,
    GPU_BUFFER_USAGE_DYNAMIC,
    GPU_BUFFER_USAGE_STREAM,
    GPU_BUFFER_USAGE_COUNT
} GpuBufferUsage;

typedef struct GpuBuffer {
    u32 ID;
    u64 capacity;
    GpuBufferUsage usage;
} GpuBuffer;

#define INVALID_GPU_BUFFER ((GpuBuffer){ 0 })

GpuBuffer gpu_buffer_create(GpuBufferUsage usage, u64 capacity, const void* initial_data, u64 initial_size);
void      gpu_buffer_destroy(GpuBuffer* buffer);
void      gpu_buffer_upload(GpuBuffer * buffer, const void* data, u64 size);
void      gpu_buffer_update(GpuBuffer* buffer, u64 offset, const void* data, u64 size);
b8        gpu_buffer_is_valid(GpuBuffer buffer);
void      gpu_buffer_bind_base(GpuBuffer buffer, GpuBufferBaseTarget target, u32 binding_point);
void      gpu_buffer_orphan(GpuBuffer buffer);

GpuBufferErr gpu_buffer_last_error(void);
void         gpu_buffer_clear_error(void);
const char*  gpu_buffer_err_to_str(GpuBufferErr err);

#define GPU_BUFFER_SUCCESS (gpu_buffer_last_error() == GPU_BUFFER_OK)
#define GPU_BUFFER_LAST_ERR_STR (gpu_buffer_err_to_str(gpu_buffer_last_error()))

