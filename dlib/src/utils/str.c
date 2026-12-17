#include "dlib/def.h"
#include "dlib/memory/larena.h"
#include <dlib/utils/str.h>
#include <string.h>
#include <ctype.h>

#define STR_ERR_RET_IF(cond, err, ret_val) \
    do { if (cond) { last_err = STR_ERR_ ## err; return ret_val; } } while(0)

#define STR_ERR_RETv_IF(cond, err) \
    do { if (cond) { last_err = STR_ERR_ ## err; return ; } } while(0)

#define STR_ERR_SET_IF(cond, err) \
    do { if (cond) { last_err = STR_ERR_ ## err; } } while(0)

#define NULL_TERM '\0'

static _Thread_local StringErr last_err = STR_OK;

char *str_to_cstr(LinearArena arena, String s) {
    last_err = STR_OK;

    STR_ERR_RET_IF(!arena, NULL_ARENA, NULL);
    STR_ERR_RET_IF(!s.bytes, NULL_STR_BYTES, NULL);

    char * cstr = larena_push_arr(arena, char, s.len + 1);
    memcpy(cstr, s.bytes, s.len);
    cstr[ s.len ] = NULL_TERM;

    return cstr;
}

String str_concat(LinearArena arena, String s1, String s2) {
    last_err = STR_OK;

    STR_ERR_RET_IF(!arena, NULL_ARENA, STR_EMPTY);
    STR_ERR_RET_IF(!s1.bytes || !s2.bytes, NULL_STR_BYTES, STR_EMPTY);

    if (s1.len + s2.len <= 0) return STR_EMPTY;

    char * chars = larena_push_arr(arena, char, s1.len + s2.len + 1);
    memcpy(chars, s1.bytes, s1.len);
    memcpy(chars + s1.len, s2.bytes, s2.len);
    chars[ s1.len + s2.len ] = NULL_TERM;

    return (String){ .bytes = chars, .len = s1.len + s2.len };
}

String str_concat_delim(LinearArena arena, String s1, String s2, char delim) {
    last_err = STR_OK;

    STR_ERR_RET_IF(!arena, NULL_ARENA, STR_EMPTY);
    STR_ERR_RET_IF(!s1.bytes || !s2.bytes, NULL_STR_BYTES, STR_EMPTY);

    char * chars = larena_push_arr(arena, char, s1.len + s2.len + 2);
    memcpy(chars, s1.bytes, s1.len);
    memcpy(chars + s1.len + 1, s2.bytes, s2.len);
    chars[ s1.len ] = delim;
    chars[ s1.len + s2.len  + 1 ] = NULL_TERM;

    return (String){ .bytes = chars, .len = s1.len + s2.len + 1 };
}

String str_cp(LinearArena arena, String s) {
    last_err = STR_OK;

    STR_ERR_RET_IF(!arena, NULL_ARENA, STR_EMPTY);
    STR_ERR_RET_IF(!s.bytes, NULL_STR_BYTES, STR_EMPTY);

    if (s.len <= 0) return STR_EMPTY;

    char * chars = larena_push_arr(arena, char, s.len + 1);
    memcpy(chars, s.bytes, s.len);
    chars[ s.len ] = NULL_TERM;

    return (String){ .bytes = chars, .len = s.len };
}

String str_fmt(LinearArena arena, const char *fmt, ...) {
    last_err = STR_OK;

    va_list args;
    va_start(args, fmt);
    String s = str_vfmt(arena, fmt, args);
    va_end(args);
    return s;
}

String str_vfmt(LinearArena arena, const char *fmt, va_list args) {
    last_err = STR_OK;

    STR_ERR_RET_IF(!arena, NULL_ARENA, STR_EMPTY);
    STR_ERR_RET_IF(!fmt, NULL_ARG, STR_EMPTY);

    va_list args_cp;
    va_copy(args_cp, args);
    u64 len = vsnprintf(NULL, 0, fmt, args_cp);
    va_end(args_cp);

    if (len == 0) return STR_EMPTY;

    char* bytes = larena_push_arr(arena, char, len + 1);

    vsnprintf(bytes, len + 1, fmt, args);
    bytes[len] = '\0';

    return (String){ .bytes = bytes, .len = len };
}

String str_lower(LinearArena arena, String s) {
    last_err = STR_OK;

    STR_ERR_RET_IF(!arena, NULL_ARENA, STR_EMPTY);
    STR_ERR_RET_IF(!s.bytes, NULL_STR_BYTES, STR_EMPTY);

    char * bytes = larena_push_arr(arena, char, s.len + 1);

    for (u64 i = 0; i < s.len; i++)
    {
        bytes[ i ] = tolower(s.bytes[ i ]);
    }

    bytes[ s.len ] = '\0';

    return (String){ .bytes = bytes, .len = s.len };
}

String str_upper(LinearArena arena, String s) {
    last_err = STR_OK;

    STR_ERR_RET_IF(!arena, NULL_ARENA, STR_EMPTY);
    STR_ERR_RET_IF(!s.bytes, NULL_STR_BYTES, STR_EMPTY);

    char * bytes = larena_push_arr(arena, char, s.len + 1);

    for (u64 i = 0; i < s.len; i++)
    {
        bytes[ i ] = toupper(s.bytes[ i ]);
    }

    bytes[ s.len ] = NULL_TERM;

    return (String){ .bytes = bytes, .len = s.len };
}

String str_replace_char(LinearArena arena, String s, char from, char to) {
    last_err = STR_OK;

    STR_ERR_RET_IF(!arena, NULL_ARENA, STR_EMPTY);
    STR_ERR_RET_IF(!s.bytes, NULL_STR_BYTES, STR_EMPTY);

    char* bytes = larena_push_arr(arena, char, s.len + 1);

    for (u64 i = 0; i < s.len; i++)
    {
        bytes[ i ] = s.bytes[ i ] == from ? to : s.bytes[ i ];
    }
    bytes[ s.len ] = NULL_TERM;

    return (String){ .bytes = bytes, .len = s.len };
}

String str_chars(const char chars[], u64 count) {
    last_err = STR_OK;

    STR_ERR_RET_IF(!chars, NULL_ARG, STR_EMPTY);
    return (String){ .bytes = chars, .len = count };
}

String str_cstr(const char *cstr) {
    last_err = STR_OK;

    STR_ERR_RET_IF(!cstr, NULL_ARG, STR_EMPTY);

    String res = { .bytes = cstr, .len = strlen(cstr) };

    return res;
}

String str_substr(String s, u64 start, u64 len) {
    last_err = STR_OK;

    STR_ERR_RET_IF(!s.bytes, NULL_STR_BYTES, STR_EMPTY);

    start = MIN(start, s.len - 1);
    len   = MIN(s.len - start, len);

    return (String){ .bytes = s.bytes + start, .len = len };
}

String str_skip(String s, u64 n) {
    last_err = STR_OK;

    STR_ERR_RET_IF(!s.bytes, NULL_STR_BYTES, STR_EMPTY);

    n = MIN(n, s.len);

    return (String){ .bytes = s.bytes + n, .len = s.len - n };
}

String str_chop(String s, u64 n) {
    last_err = STR_OK;

    STR_ERR_RET_IF(!s.bytes, NULL_STR_BYTES, STR_EMPTY);

    n = MIN(n, s.len);

    return (String){ .bytes = s.bytes, .len = s.len - n };
}

String str_trim(String s) {
    last_err = STR_OK;

    STR_ERR_RET_IF(!s.bytes, NULL_STR_BYTES, STR_EMPTY);

    if (s.len == 0) return STR_EMPTY;

    u64 start = 0, last = s.len - 1;

    while (start < s.len && isspace(s.bytes[start])) start++;
    if (start == s.len) return STR_EMPTY;

    while (last >= start && isspace(s.bytes[last])) last--;
    if (last <= start) return STR_EMPTY;

    return (String){ .bytes = s.bytes + start, .len = last - start + 1 };
}

String str_trim_right(String s) {
    last_err = STR_OK;

    STR_ERR_RET_IF(!s.bytes, NULL_STR_BYTES, STR_EMPTY);

    if (s.len == 0) return STR_EMPTY;

    u64 len = s.len;
    while (len > 0 && isspace(s.bytes[ len - 1 ])) { len--; }

    return (String){ .bytes = s.bytes, .len = len };
}

String str_trim_left(String s) {
    last_err = STR_OK;

    STR_ERR_RET_IF(!s.bytes, NULL_STR_BYTES, STR_EMPTY);

    if (s.len == 0) return STR_EMPTY;

    u64 start = 0;
    while (start < s.len && isspace(s.bytes[ start ])) { start++; }

    return (String){ .bytes = s.bytes + start, .len = s.len - start };
}

String str_chars_cp(LinearArena arena, const char chars[], u64 count) {
    last_err = STR_OK;

    STR_ERR_RET_IF(!arena, NULL_ARENA, STR_EMPTY);
    STR_ERR_RET_IF(!chars, NULL_ARG, STR_EMPTY);

    if (!count) return STR_EMPTY;

    char* data = larena_push_arr(arena, char, count + 1);
    memcpy(data, chars, count);
    data[ count ] = NULL_TERM;

    return (String){ .bytes = data, .len = count };
}

String str_substr_cp(LinearArena arena, String s, u64 start, u64 len) {
    last_err = STR_OK;

    STR_ERR_RET_IF(!arena, NULL_ARENA, STR_EMPTY);
    STR_ERR_RET_IF(!s.bytes, NULL_STR_BYTES, STR_EMPTY);

    if (!len || start + 1 >= s.len || start + len > s.len) return STR_EMPTY;

    char* data = larena_push_arr(arena, char, len + 1);
    memcpy(data, s.bytes + start, len);
    data[ len ] = NULL_TERM; 

    return (String){ .bytes = data, .len = len };
}

String str_skip_cp(LinearArena arena, String s, u64 n) {
    last_err = STR_OK;

    STR_ERR_RET_IF(!arena, NULL_ARENA, STR_EMPTY);
    STR_ERR_RET_IF(!s.bytes, NULL_STR_BYTES, STR_EMPTY);

    if (n >= s.len) return STR_EMPTY;

    u64 new_len = s.len - n;
    char* data = larena_push_arr(arena, char, new_len + 1);
    memcpy(data, s.bytes + n, new_len);
    data[ new_len ] = NULL_TERM;

    return (String){ .bytes = data, .len = new_len };
}

String str_chop_cp(LinearArena arena, String s, u64 n) {
    last_err = STR_OK;

    STR_ERR_RET_IF(!arena, NULL_ARENA, STR_EMPTY);
    STR_ERR_RET_IF(!s.bytes, NULL_STR_BYTES, STR_EMPTY);

    if (n >= s.len) return STR_EMPTY;

    u64 new_len = s.len - n;
    char* data = larena_push_arr(arena, char, new_len + 1);
    memcpy(data, s.bytes, new_len);
    data[ new_len ] = NULL_TERM;

    return (String){ .bytes = data, .len = new_len };
}

String str_trim_cp(LinearArena arena, String s) {
    last_err = STR_OK;

    STR_ERR_RET_IF(!arena, NULL_ARENA, STR_EMPTY);

    String trimed = str_trim(s);
    return str_cp(arena, trimed);
}

String str_trim_right_cp(LinearArena arena, String s) {
    last_err = STR_OK;

    STR_ERR_RET_IF(!arena, NULL_ARENA, STR_EMPTY);

    String trimed = str_trim_right(s);
    return str_cp(arena, trimed);
}

String str_trim_left_cp(LinearArena arena, String s) {
    last_err = STR_OK;

    STR_ERR_RET_IF(!arena, NULL_ARENA, STR_EMPTY);

    String trimed = str_trim_left(s);
    return str_cp(arena, trimed);
}

String str_between(String s, char first, char last) {
    last_err = STR_OK;

    STR_ERR_RET_IF(!s.bytes, NULL_STR_BYTES, STR_EMPTY);

    if (!s.len) return STR_EMPTY;

    u64 start = 0, end = s.len - 1;
    while (start <= end && s.bytes[ start++ ] != first);
    while (start <= end && s.bytes[ end--   ] != last) ;

    if (end <= start) return STR_EMPTY;

    return (String){ .bytes = s.bytes + start, .len = end - start + 1 };
}

String str_between_cp(LinearArena arena, String s, char first, char last) {
    last_err = STR_OK;

    STR_ERR_RET_IF(!arena, NULL_ARENA, STR_EMPTY);
    STR_ERR_RET_IF(!s.bytes, NULL_STR_BYTES, STR_EMPTY);

    return str_cp(arena, str_between(s, first, last));
}

u64 str_find(String str, String substr, u64 start) {
    last_err = STR_OK;

    STR_ERR_RET_IF(!str.bytes, NULL_STR_BYTES, STR_NPOS);
    STR_ERR_RET_IF(!substr.bytes, NULL_STR_BYTES, STR_NPOS);

    if (start + 1 > str.len || substr.len > str.len - start) {
        last_err = STR_ERR_OUT_OF_BOUNDS;
        return STR_NPOS;
    }

    for (u64 i = start; i < str.len - substr.len - 1; i++) {
        b8 found = true;
        for (u64 j = 0; j <substr.len; j++) {
            if (str.bytes[ i + j ] != substr.bytes[ j ]) {
                found = false;
                break;
            }
        }
        if (found) return i;
    }
    return STR_NPOS;
}

u64 str_find_char(String str, char c, u64 start) {
    last_err = STR_OK;

    STR_ERR_RET_IF(!str.bytes, NULL_STR_BYTES, STR_NPOS);
    STR_ERR_RET_IF(start >= str.len, OUT_OF_BOUNDS, STR_NPOS);

    for (u64 i = start; i < str.len - 1; i++) {
        if (str.bytes[ i ] == c) return i;
    }

    return STR_NPOS;
}

u64 str_rfind_char(String str, char c) {
    last_err = STR_OK;

    STR_ERR_RET_IF(!str.bytes, NULL_STR_BYTES, STR_NPOS);
    STR_ERR_RET_IF(!str.len, OUT_OF_BOUNDS, STR_NPOS);

    for (u64 i = str.len - 1; i > 0; i--) {
        if (str.bytes[ i ] == c) return i;
    }

    return str.bytes[ 0 ] == c ? 0 : STR_NPOS;
}

u64 str_hash(String s) {
    last_err = STR_OK;

    STR_ERR_RET_IF(!s.bytes, NULL_STR_BYTES, 0);

    const u64 off = STR_HASH_SEED;
    const u64 prm = 1099511628211ULL;

    u64 h = off;
    for (const char* b = s.bytes; b < s.bytes + s.len; b++) {
        h ^= *b;
        h *= prm;
    }

    return h;
}

u64 str_hash_update(u64 h, String s) {
    last_err = STR_OK;

    STR_ERR_RET_IF(!s.bytes, NULL_STR_BYTES, h);

    const u64 prm = 1099511628211ULL;

    for (const char* b = s.bytes; b < s.bytes + s.len; b++) {
        h ^= *b;
        h *= prm;
    }

    return h;
}

i32 str_cmp(String s1, String s2) {
    last_err = STR_OK;

    STR_ERR_RET_IF(!s1.bytes, NULL_STR_BYTES, 0);
    STR_ERR_RET_IF(!s2.bytes, NULL_STR_BYTES, 0);

    const char* b1 = s1.bytes, *b2 = s2.bytes;
    while(b1 < s1.bytes + s1.len && (*b1 == *b2))
    {
        b1++;
        b2++;
    }

    const i32 res = *(const u8*)b1 - *(const u8*)b2;
    return res > 0 ? 1 : res < 0 ? -1 : 0;
}

b8 str_is_num(String s) {
    last_err = STR_OK;

    STR_ERR_RET_IF(!s.bytes, NULL_STR_BYTES, false);

    TODO();

    return false;
}

b8 str_is_alpha_num(String s) {
    last_err = STR_OK;

    STR_ERR_RET_IF(!s.bytes, NULL_STR_BYTES, false);

    TODO();

    return false;
}

b8 str_is_empty(String s) {
    // STR_ERR_RET_IF(!s.bytes, NULL_STR_BYTES, true);
    return s.len == 0 || !s.bytes;
}

b8 str_eq(String s1, String s2)
{
    last_err = STR_OK;

    STR_ERR_RET_IF(!s1.bytes || !s2.bytes, NULL_STR_BYTES, true);
    if (s1.len != s2.len) return false;

    for (u32 i = 0; i < s1.len; i++)
    {
        if (s1.bytes[i] != s2.bytes[i]) return false;
    }
    return true;
}

b8 str_eq_no_case(String s1, String s2) {
    last_err = STR_OK;

    STR_ERR_RET_IF(!s1.bytes || !s2.bytes, NULL_STR_BYTES, true);
    if (s1.len != s2.len) return false;

    for (u32 i = 0; i < s1.len; i++)
    {
        if (tolower(s1.bytes[i]) != tolower(s2.bytes[i]))
            return false;
    }
    return true;
}

b8 str_start_with(String s, String pref) {
    last_err = STR_OK;

    STR_ERR_RET_IF(!s.bytes || !pref.bytes, NULL_STR_BYTES, true);

    if (pref.len > s.len) return false;
    for (u64 i = 0; i < pref.len; i++) {
        if (pref.bytes[ i ] != s.bytes[ i ])
            return false;
    }
    return true;
}

b8 str_end_with(String s, String suff) {
    last_err = STR_OK;

    STR_ERR_RET_IF(!s.bytes || !suff.bytes, NULL_STR_BYTES, true);

    if (suff.len > s.len) return false;
    for (u64 i = 0; i < suff.len; i++) {
        if (s.bytes[ s.len - 1 - i ] != suff.bytes[ suff.len - 1 - i ])
            return false;
    }
    return true;
}

b8 str_contain(String s, String sub) {
    last_err = STR_OK;

    STR_ERR_RET_IF(!s.bytes || !sub.bytes, NULL_STR_BYTES, true);

    if (sub.len > s.len) return false;

    for (u64 i = 0; i < s.len - sub.len; i++) {
        b8 OK = true;
        for (u64 j = 0; j < sub.len; j++) {
            if (s.bytes[ i + j ] != sub.bytes[ j ]) {
                OK = false;
                break;
            }
        }
        if (OK) return true;
    }
    return false;
}

b8 str_next_split(String* rest, char delim, String* out)
{
    last_err = STR_OK;

    STR_ERR_RET_IF(!rest, NULL_ARG, false);
    // STR_ERR_RET_IF(!out, NULL_ARG, false); - maybe needed to count number of pieces...
    STR_ERR_RET_IF(!rest->bytes, NULL_STR_BYTES, false);

    if (rest->len == 0) return false;

    String o = { .bytes = rest->bytes, .len = 0 };
    u32 len = rest->len;

    while (o.len < len)
    {
        if (*(rest->bytes) != delim)
        {
            o.len++;
            rest->bytes++;
            rest->len--;
        }
        else {
            rest->bytes++;
            rest->len--;
            break;
        }
    }

    if (out) *out = o;

    return true;
}

b8 str_next_line(String* rest, String *out) {
    last_err = STR_OK;

    STR_ERR_RET_IF(!rest, NULL_ARG, false);
    // STR_ERR_RET_IF(!out, NULL_ARG, false); - maybe needed to count number of pieces...
    STR_ERR_RET_IF(!rest->bytes, NULL_STR_BYTES, false);

    if (rest->len == 0) return false;

    String o = { .bytes = rest->bytes, .len = 0 };
    u32 len = rest->len;

    while (o.len < len)
    {
        b8 is_bn = *(rest->bytes) == '\n';
        b8 is_bnbr = rest->bytes + 1 < o.bytes + len && rest->bytes[0] == '\r' && rest->bytes[1] == '\n';
        if (!is_bn && !is_bnbr) {
            o.len++;
            rest->bytes++;
            rest->len--;
        }
        else {
            rest->bytes += is_bnbr ? 2 : 1;
            rest->len   -= is_bnbr ? 2 : 1;
            break;
        }
    }

    if (out) *out = o;

    return true;
}

b8 str_next_token(String* rest, String *out) {
    last_err = STR_OK;

    STR_ERR_RET_IF(!rest, NULL_ARG, false);
    // STR_ERR_RET_IF(!out, NULL_ARG, false); - maybe needed to count number of pieces...
    STR_ERR_RET_IF(!rest->bytes, NULL_STR_BYTES, false);

    if (rest->len == 0) return false;

    String o = { .bytes = rest->bytes, .len = 0 };
    u32 len = rest->len;

    while (o.len < len)
    {
        if (!isspace(*(rest->bytes)))
        {
            o.len++;
            rest->bytes++;
            rest->len--;
        }
        else {
            while (isspace(*(rest->bytes))) {
                rest->bytes++;
                rest->len--;
            }
            break;
        }
    }

    if (out) *out = o;

    return true;
}

b8 str_to_u64(String s, u64* out) {
    UNUSED(s, out);
    TODO();
    return false;
}

b8 str_to_i64(String s, i64* out) {
    UNUSED(s, out);
    TODO();
    return false;
}

void str_list_push(LinearArena arena, StringList* list, String s) {
    last_err = STR_OK;

    STR_ERR_RETv_IF(!arena, NULL_ARENA);
    STR_ERR_RETv_IF(!list, NULL_ARG);
    STR_ERR_RETv_IF(!s.bytes, NULL_STR_BYTES);

    if (str_is_empty(s)) return;

    if (list->last) {
        list->last->next = larena_push_struct(arena, StringListNode);
        list->last = list->last->next;
    } else {
        list->first = larena_push_struct(arena, StringListNode);
        list->last = list->first;
    }

    list->last->str = s;
    list->nodes_count++;
    list->total_nodes_strs_len += s.len;
}

void str_list_push_cp(LinearArena arena, StringList* list, String s) {
    last_err = STR_OK;

    STR_ERR_RETv_IF(!arena, NULL_ARENA);
    STR_ERR_RETv_IF(!list, NULL_ARG);
    STR_ERR_RETv_IF(!s.bytes, NULL_STR_BYTES);

    if (str_is_empty(s)) return;

    if (list->last) {
        list->last->next = larena_push_struct(arena, StringListNode);
        list->last = list->last->next;
    } else {
        list->first = larena_push_struct(arena, StringListNode);
        list->last = list->first;
    }

    list->last->str = str_cp(arena, s);
    list->nodes_count++;
    list->total_nodes_strs_len += s.len;
}

StringList str_split_char(LinearArena arena, String s, char delim) {
    last_err = STR_OK;

    StringList list = { 0 };

    STR_ERR_RET_IF(!arena, NULL_ARENA, list);
    STR_ERR_RET_IF(!s.bytes, NULL_STR_BYTES, list);

    String split = STR_EMPTY;
    while (str_next_split(&s, delim, &split)) {
        str_list_push(arena, &list, split);
    }

    return list;
}

StringList str_split_lines(LinearArena arena, String s) {
    last_err = STR_OK;

    StringList list = { 0 };

    STR_ERR_RET_IF(!arena, NULL_ARENA, list);
    STR_ERR_RET_IF(!s.bytes, NULL_STR_BYTES, list);

    String split = STR_EMPTY;
    while (str_next_line(&s, &split)) {
        str_list_push(arena, &list, split);
    }

    return list;
}

StringList str_split_tokens(LinearArena arena, String s) {
    last_err = STR_OK;

    StringList list = { 0 };

    STR_ERR_RET_IF(!arena, NULL_ARENA, list);
    STR_ERR_RET_IF(!s.bytes, NULL_STR_BYTES, list);

    String split = STR_EMPTY;
    while (str_next_token(&s, &split)) {
        str_list_push(arena, &list, split);
    }

    return list;
}

StringList str_split_char_cp(LinearArena arena, String s, char delim) {
    last_err = STR_OK;

    StringList list = { 0 };

    STR_ERR_RET_IF(!arena, NULL_ARENA, list);
    STR_ERR_RET_IF(!s.bytes, NULL_STR_BYTES, list);

    String split = STR_EMPTY;
    while (str_next_split(&s, delim, &split)) {
        str_list_push_cp(arena, &list, split);
    }

    return list;
}

StringList str_split_lines_cp(LinearArena arena, String s) {
    last_err = STR_OK;

    StringList list = { 0 };

    STR_ERR_RET_IF(!arena, NULL_ARENA, list);
    STR_ERR_RET_IF(!s.bytes, NULL_STR_BYTES, list);

    String split = STR_EMPTY;
    while (str_next_line(&s, &split)) {
        str_list_push_cp(arena, &list, split);
    }

    return list;
}

StringList str_split_tokens_cp(LinearArena arena, String s) {
    last_err = STR_OK;

    StringList list = { 0 };

    STR_ERR_RET_IF(!arena, NULL_ARENA, list);
    STR_ERR_RET_IF(!s.bytes, NULL_STR_BYTES, list);

    String split = STR_EMPTY;
    while (str_next_token(&s, &split)) {
        str_list_push_cp(arena, &list, split);
    }

    return list;
}

String str_list_join(LinearArena arena, StringList list, String separator) {
    last_err = STR_OK;

    STR_ERR_RET_IF(!arena, NULL_ARENA, STR_EMPTY);
    STR_ERR_RET_IF(!separator.bytes, NULL_STR_BYTES, STR_EMPTY);

    if (!list.total_nodes_strs_len) return STR_EMPTY;

    u64 len = list.total_nodes_strs_len + separator.len * (list.nodes_count - 1);
    char* bytes = larena_push_arr(arena, char, len + 1);

    u64 off = 0;
    StringListNode* n = list.first;
    while (n) {
        memcpy(bytes + off, n->str.bytes, n->str.len);
        off += n->str.len;
        memcpy(bytes + off, separator.bytes, separator.len);
        off += separator.len;
        n = n->next;
    }
    bytes[ len ] = NULL_TERM;

    return (String){ .bytes = bytes, .len = len };
}

StringBuilder sb_create(LinearArena arena, u64 initial_capacity) {
    last_err = STR_OK;

    StringBuilder sb = { 0 };

    STR_ERR_RET_IF(!initial_capacity, ZERO_INIT_CAPACITY, sb);

    if (!arena) {
        sb.arena = larena_create(STR_BUILDER_RESERVE, STR_BUILDER_INIT_COMMIT);
        sb.arena_owned = true;
    } else {
        sb.arena = arena;
        sb.arena_owned = false;
    }

    sb.len   = 0;
    sb.cap   = initial_capacity;
    sb.data  = larena_push_arr(sb.arena, char, sb.cap);

    return sb;
}

StringErr str_error(void)
{
    return last_err;
}

const char* str_err_str(StringErr err)
{
    last_err = STR_OK;

    static const char* err_strings[ STR_ERR_COUNT ] = {
        [STR_ERR_NO_ERROR] = "No Error"
    };
    if (err >= 0 && err < STR_ERR_COUNT)
        return err_strings[ err ];
    return "Str Unknown Error";
}

