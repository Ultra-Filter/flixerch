#include "dlib/memory/larena.h"
#include "dlib/utils/str.h"
#include <dlib/def.h>
#include <dlib/utils/path.h>
#include <dlib/platform/platform.h>
// #include "core/utils/logger.h"

#if defined(DWINDOWS)

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#define MAKE_SURE_PLAT_INIT() do { if (!ctx.initialized) { platform_init(); } } while(0)

typedef struct Path16 {
    u16 bytes [ PATH_MAX_SIZE + 1 ];
    u32 len;
} Path16;

static struct Win32_Context {
    b8 initialized;
    SYSTEM_INFO sys_info;
    u64 time_freq;
    b8 term_proccessing_enabled;
} ctx;

static _Thread_local struct Win32_Thread_Context {
    u64 total_reserved, total_commited, total_decommited, total_freed, total_allocation_times;
    PlatformErr last_err;
} tctx;

static Path16 path16_from_path(const Path* p);

void platform_init(void)
{
    if (ctx.initialized) return;

    GetSystemInfo(&ctx.sys_info);
    LARGE_INTEGER freq;
    QueryPerformanceFrequency(&freq);
    ctx.time_freq = (u64)freq.QuadPart;
    ctx.initialized = true;

    HANDLE output_h = GetStdHandle(STD_OUTPUT_HANDLE);
    HANDLE error_h = GetStdHandle(STD_ERROR_HANDLE);

    DWORD mode = 0;
    GetConsoleMode(output_h, &mode);
    SetConsoleMode(output_h, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
    SetConsoleOutputCP(CP_UTF8);
    GetConsoleMode(output_h, &mode);
    ctx.term_proccessing_enabled = (mode & ENABLE_VIRTUAL_TERMINAL_PROCESSING);

    GetConsoleMode(error_h, &mode);
    SetConsoleMode(error_h, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
    SetConsoleOutputCP(CP_UTF8);
    GetConsoleMode(error_h, &mode);
    ctx.term_proccessing_enabled &= (mode & ENABLE_VIRTUAL_TERMINAL_PROCESSING);
}

void * plat_mem_reserve(u64 size)
{
    tctx.total_allocation_times += 1;
    tctx.total_reserved += size;
    void* block = VirtualAlloc(NULL, size, MEM_RESERVE, PAGE_READWRITE);
    return block;
}

void plat_mem_free(void *reserved)
{
    tctx.total_freed += 1;
    VirtualFree(reserved, 0, MEM_RELEASE);
}

b8 plat_mem_commit(void *b, u64 commit_size)
{
    tctx.total_commited += commit_size;
    void* block = VirtualAlloc(b, commit_size, MEM_COMMIT, PAGE_READWRITE);
    return (block != NULL);
}

b8 plat_mem_decommit(void *b, u64 decommit_size)
{
    tctx.total_decommited += decommit_size;
    BOOL res = VirtualFree(b, decommit_size, MEM_DECOMMIT);
    return (b8)res;
}

u64 plat_page_size(void)
{
    MAKE_SURE_PLAT_INIT();
    return (u64)ctx.sys_info.dwPageSize;
}

b8 plat_OS_error(char *buff, u64 buff_size)
{
    DWORD dw = GetLastError();

    DWORD res = FormatMessage(
        FORMAT_MESSAGE_FROM_SYSTEM |
        FORMAT_MESSAGE_IGNORE_INSERTS,
        NULL,
        dw,
        MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
        buff,
        buff_size,
        NULL
    );

    return (b8)(res != 0);
}

u32 plat_num_cores(void)
{
    MAKE_SURE_PLAT_INIT();
    return (u32)ctx.sys_info.dwNumberOfProcessors;
}

u64 plat_time_ticks(void)
{
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    return (u64)t.QuadPart;
}

u64 plat_time_freq( void )
{
    MAKE_SURE_PLAT_INIT();
    return ctx.time_freq;
}

void plat_console_write(const char *msg, b8 err)
{
    // TODO: mutex when multiple threads exists...
	HANDLE console_handle = GetStdHandle(err ? STD_ERROR_HANDLE : STD_OUTPUT_HANDLE);

    u64 number_to_write = strlen(msg);
    DWORD number_written;
	BOOL res = WriteFile(console_handle, msg, number_to_write, &number_written, NULL);

    if (!res || number_to_write != number_written)
    {
        TODO();
        // error
    }
}

b8 plat_support_ansi_colors(void)
{
    MAKE_SURE_PLAT_INIT();
    return ctx.term_proccessing_enabled;
}

DateTime plat_datetime(void)
{
    SYSTEMTIME st;
    GetLocalTime(&st);

    DateTime pdt = (DateTime){
        .year       = (u32)st.wYear,
        .month      = (u8)st.wMonth,
        .day        = (u8)st.wDay,
        .hour       = (u8)st.wHour,
        .minute     = (u8)st.wMinute,
        .second     = (u8)st.wSecond,
        .milisecond = (u32)st.wMilliseconds
    };

    return pdt;
}

static Path16 path16_from_path(const Path* p)
{
    Path16 out = { 0 };
    int res = MultiByteToWideChar(
        CP_UTF8,
        0,
        p->bytes,
        -1,
        out.bytes,
        PATH_MAX_SIZE
    );
    if (res >= PATH_MAX_SIZE) { TODO(/* Error */); }
    out.len = res;
    out.bytes[ out.len ] = (u16)'\0';
    return out;
}

b8 plat_file_append(const Path* file_path, String data)
{
    UNUSED(file_path, data);
    return false;
}

String plat_file_read(const Path* path, LinearArena arena) {
    if (!arena) {
        tctx.last_err = PLAT_ERR_NULL_ARENA;
        return STR_EMPTY;
    }
    if (!path) {
        tctx.last_err = PLAT_ERR_NULL_PATH;
        return STR_EMPTY;
    }

    Path16 p16 = path16_from_path(path);
    HANDLE h = CreateFileW(
        p16.bytes, GENERIC_READ,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
        NULL,
        OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL,
        NULL
    );

    if (h == INVALID_HANDLE_VALUE) {
        DWORD os_err = GetLastError();
        CloseHandle(h);
        if (os_err == ERROR_FILE_NOT_FOUND) {
            tctx.last_err = PLAT_ERR_FILE_NOT_FOUND;
            return STR_EMPTY;
        }
        else {
            tctx.last_err = PLAT_ERR_UNKNOWN;
            return STR_EMPTY;
        }
    }

    LARGE_INTEGER size = { 0 };
    if (!GetFileSizeEx(h, &size)) {
        tctx.last_err = PLAT_ERR_UNKNOWN;
    }

    if (size.QuadPart) {
        u64 rewind_pos = arena->used;
        char* buff = larena_push_arr(arena, char, size.QuadPart + 1);
        DWORD bytes_read = 0;

        if (!ReadFile(h, buff, size.QuadPart, &bytes_read, NULL)) {
            tctx.last_err = PLAT_ERR_UNKNOWN;
            CloseHandle(h);
            larena_rewind(arena, rewind_pos);
            return STR_EMPTY;
        }

        buff[ bytes_read ] = '\0';

        CloseHandle(h);
        return str_chars(buff, bytes_read);
    }

    CloseHandle(h);
    return STR_EMPTY;
}

PlatformErr plat_error(void) { return tctx.last_err; }
const char* plat_err_str(PlatformErr err) {
    static const char* tostr [ PLAT_ERR_COUNT ] = {
    [PLAT_ERR_NO_ERR]         = "No Error",
    [PLAT_ERR_NULL_ARENA]     = "NULL Arena",
    [PLAT_ERR_NULL_PATH]      = "NULL Path",
    [PLAT_ERR_FILE_NOT_FOUND] = "File Not Found",
    [PLAT_ERR_UNKNOWN]        = "OS Unknown Error",
    };
    if (err >= 0 && err < PLAT_ERR_COUNT) return tostr[ err ];
    return "Unknwon Error";
}
// File file_open(const Path *path, FileSysOpenMode open_mode, FileSysFileAccess access)
// {
//     File f = { 
//         .valid = false,
//         .handle = INVALID_HANDLE_VALUE,
//         .access = access
//     };

//     HANDLE fh = INVALID_HANDLE_VALUE;
//     Path16 p = path16_from_path(path);
//     DWORD a = (access & FS_FILE_ACCESS_READ) ? FILE_GENERIC_READ : 0;
//     a |= (access & FS_FILE_ACCESS_WRITE) ? FILE_GENERIC_WRITE : 0;

//     switch (open_mode)
//     {
//         case FS_FILE_OPEN_MODE_CREATE: 
//         {
//             fh = CreateFileW(p.bytes, a, FILE_SHARE_READ, NULL, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, NULL);
//         } break;
//         case FS_FILE_OPEN_MODE_CREATE_OR_TRUNC: 
//         {
//             fh = CreateFileW(p.bytes, a, FILE_SHARE_READ, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
//         } break;
//         case FS_FILE_OPEN_MODE_OPEN_EXIST: 
//         {
//             fh = CreateFileW(p.bytes, a, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
//         } break;
//         case FS_FILE_OPEN_MODE_OPEN_EXIST_OR_CREATE: 
//         {
//             fh = CreateFileW(p.bytes, a, FILE_SHARE_READ, NULL, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
//         } break;
//         default:
//             break;
//     }

//     if (fh != INVALID_HANDLE_VALUE)
//     {
//         f.handle = fh;
//         f.valid  = true;
//     }

//     return f;
// }

// void file_close(File *f)
// {
//     if (!f->valid) return;

//     CloseHandle(f->handle);
//     f->handle = INVALID_HANDLE_VALUE;
//     f->valid = false;
// }

// b8 file_write(File f, FileSysFileMode mode, Str s)
// {
//     if (!f.valid) return false;
//     if (f.handle == INVALID_HANDLE_VALUE) return false;
//     if (!(f.access & FS_FILE_ACCESS_WRITE)) return false;

//     DWORD written = 0;
//     if (mode == FS_FILE_MODE_WRITE_OVERRIDE)
//     {
//         return WriteFile(f.handle, s.bytes, s.len, &written, NULL) && written == s.len;
//     }
//     else if (mode == FS_FILE_MODE_APPEND)
//     {
//         OVERLAPPED ol = { 0 };
//         ol.Offset = 0xFFFFFFFF;
//         ol.OffsetHigh = 0xFFFFFFFF;

//         return WriteFile(f.handle, s.bytes, s.len, &written, &ol) && written == s.len;
//     }
//     return false;
// }

// Str file_read_whole_path(const Path *p, LinearArena arena) { 
//     Path16 path = path16_from_path(p);
//     HANDLE h = CreateFileW(path.bytes, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
//     if (h != INVALID_HANDLE_VALUE)
//     {
//         LARGE_INTEGER file_size = {0};
//         if (!GetFileSizeEx(h, &file_size))
//         {
//             CloseHandle(h);
//             return STR_EMPTY;
//         }
//         if (file_size.QuadPart == 0) return STR_EMPTY;
//         u8* buffer = larena_push_arr(arena, u8, file_size.QuadPart);
//         DWORD read;
//         BOOL res = ReadFile(h, buffer, file_size.QuadPart, &read, NULL);
//         if (!res)
//         {
//             CloseHandle(h);
//             return STR_EMPTY;
//         }
//         CloseHandle(h);
//         return str_chars((const char*)buffer, file_size.QuadPart);
//     }
//     return STR_EMPTY;
// }

#endif
