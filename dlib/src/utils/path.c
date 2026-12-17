#include <dlib/utils/path.h>
#include <dlib/memory/larena.h>
#include <dlib/utils/str.h>
#include <string.h>

static _Thread_local PathErr last_err = PATH_OK;

#define PATH_ERR_RET_IF(cond, err, ret_val) \
    do { if (cond) { last_err = PATH_ERR_ ## err; return ret_val; } } while(0)

#define PATH_ERR_RETv_IF(cond, err) \
    do { if (cond) { last_err = PATH_ERR_ ## err; return; } } while(0)

static void path_normalize(Path* p)
{
    assert(p && p->len < PATH_MAX_SIZE);

    u32 pieces_count = 0;
    struct StrPiece {
        String str;
        b8 use;
    } pieces[ PATH_MAX_SIZE ] = { 0 };
    char pli[ PATH_MAX_SIZE ] = { 0 };

    memcpy(pli, p->bytes, p->len);

    for (char* ppli = pli; ppli < pli + p->len; ppli++)
    {
        *ppli = (*ppli == '\\') ? '/' : *ppli;
    }

    String plis = str_chars(pli, p->len);
    String next = STR_EMPTY;

    while (str_next_split(&plis, '/', &next))
    {
        pieces[pieces_count++].str = next;
    }

    for (u32 i = 0; i < pieces_count; i++)
    {
        if (str_is_empty(pieces[i].str) || str_eq(pieces[i].str, STR_LIT(".")))
        {
            pieces[i].use = false;
        }
        else if (str_eq(pieces[i].str, STR_LIT("..")))
        {
            PATH_ERR_RETv_IF(i == 0, PATH_INVALID);
            u32 idx = i - 1;
            while(idx > 0 && !pieces[idx].use) idx--;
            PATH_ERR_RETv_IF(idx == 0, PATH_INVALID);
            pieces[idx].use = false;
        }
        else
        {
            pieces[i].use = true;
        }
    }

    u32 idx = 0;
    for (u32 i = 0; i < pieces_count; i++)
    {
        if (pieces[i].use)
        {
            memcpy(p->bytes + idx, pieces[i].str.bytes, pieces[i].str.len);
            idx += pieces[i].str.len;
            p->bytes[ idx++ ] = '/';
        }
    }
    if (idx) p->bytes[ --idx ] ='\0'; 
    p->len = idx;
}

Path* path_alloc_copy(LinearArena arena, const Path* p)
{
    PATH_ERR_RET_IF(!arena, NULL_ARENA, NULL);
    PATH_ERR_RET_IF(!p, NULL_PATH, NULL);
    
    Path* path = larena_push_struct(arena, Path);
    
    memcpy(path->bytes, p->bytes, p->len);
    path->bytes[ p->len ] = '\0';
    path->len = p->len;
    
    return path;
}

Path path_str(String s)
{
    PATH_ERR_RET_IF(!s.bytes, NULL_ARG, PATH_EMPTY);
    PATH_ERR_RET_IF(s.len > PATH_MAX_SIZE, PATH_TOO_LONG, PATH_EMPTY);

    Path p = { .len = s.len };
    memcpy(p.bytes, s.bytes, s.len);
    p.bytes[ p.len ] = '\0';

    path_normalize(&p);

    return p;
}

Path path_cstr(const char* cstr)
{
    PATH_ERR_RET_IF(!cstr, NULL_ARG, PATH_EMPTY);
    u32 len = strlen(cstr);

    Path p = { .len = len };
    memcpy(p.bytes, cstr, len);

    p.bytes[ p.len ] = '\0';

    path_normalize(&p);

    return p;
}

