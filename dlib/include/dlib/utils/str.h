#pragma once

#include <dlib/def.h>
#include <dlib/memory/larena.h>

#include <stdarg.h>

#define STR_NPOS U64_MAX
#define STR_HASH_SEED 0xcbf29ce484222325ULL
// Only accepts a string literal: passing a char* variable fails to compile.
#define STR_LIT(literal) (String){ .bytes = (literal), .len = sizeof("" literal) - 1 }
#define STR_EMPTY (String){ .bytes = "", .len = 0 }
#define STR_FMT "%.*s"
#define STR_ARG(s) (i32)(s).len, (s).bytes
#define WSTR_EMPTY (WideString){ .bytes = (const u16[]){ 0 }, .len = 0 }

#define UTF8_MAX_BYTES 4
#define CODEPOINT_MAX 0x10FFFFu
#define CODEPOINT_REPLACEMENT 0xFFFDu

#define STR_BUILDER_RESERVE MB(512)
#define STR_BUILDER_INIT_COMMIT KB(64)

typedef enum StringErr {
    STR_ERR_NO_ERROR,
    STR_ERR_NULL_ARENA,
    STR_ERR_NULL_STR_BYTES,
    STR_ERR_NULL_ARG,
    STR_ERR_OUT_OF_BOUNDS,
    STR_ERR_ZERO_INIT_CAPACITY,
    STR_ERR_COUNT
} StringErr;

#define STR_OK STR_ERR_NO_ERROR

typedef u32 Codepoint;

typedef struct String {
    u64 len;
    const char * bytes;
} String;

typedef struct WideString {
    u64 len;
    const u16 * bytes;
} WideString;

typedef struct DecodedCodepoint {
    Codepoint cp;   // CODEPOINT_REPLACEMENT when the sequence is invalid
    u32 size;       // bytes consumed, at least 1 when the input is not empty
    b8 valid;
} DecodedCodepoint;

typedef struct StringListNode {
    String str;
    struct StringListNode * next;
} StringListNode;

typedef struct StringList {
    StringListNode* first;
    StringListNode* last;
    u64 nodes_count;
    u64 total_nodes_strs_len;
} StringList;

typedef struct StringBuilder {
    LinearArena arena;
    b8 arena_owned;
    char* data;
    u64 len, cap;
} StringBuilder;

StringErr   str_error(void);
const char* str_err_str(StringErr err);

#define STR_SUCCESS (str_error() == STR_OK)
#define STR_LAST_ERR_STR str_err_str(str_error())


char*  str_to_cstr(LinearArena arena, String s);
String str_concat(LinearArena arena, String s1, String s2);
String str_concat_delim(LinearArena arena, String s1, String s2, char delim);
String str_cp(LinearArena arena, String s);
String str_fmt(LinearArena arena, const char* fmt, ...) PRINTF_CHECK(2, 3);
String str_vfmt(LinearArena arena, const char* fmt, va_list args);
String str_lower(LinearArena arena, String s);
String str_upper(LinearArena arena, String s);
String str_replace_char(LinearArena arena, String s, char from, char to);
String str_chars(const char chars[], u64 count);
String str_cstr(const char* cstr);
String str_substr(String s, u64 start, u64 len);
String str_skip(String s, u64 n);
String str_chop(String s, u64 n);
String str_trim(String s);
String str_trim_right(String s);
String str_trim_left(String s);
String str_chars_cp(LinearArena arena, const char chars[], u64 count);
String str_substr_cp(LinearArena arena, String s, u64 start, u64 len);
String str_skip_cp(LinearArena arena, String s, u64 n);
String str_chop_cp(LinearArena arena, String s, u64 n);
String str_trim_cp(LinearArena arena, String s);
String str_trim_right_cp(LinearArena arena, String s);
String str_trim_left_cp(LinearArena arena, String s);
String str_between(String s, char first, char last);
String str_between_cp(LinearArena arena, String s, char first, char last);
u64    str_find(String str, String substr, u64 start);
u64    str_find_char(String str, char c, u64 start);
u64    str_rfind_char(String str, char c);
u64    str_hash(String s);
u64    str_hash_update(u64 hash, String s);
i32    str_cmp(String s1, String s2);
b8     str_is_num(String s);
b8     str_is_alpha_num(String s);
b8     str_is_empty(String s);
b8     str_eq(String s1, String s2);
b8     str_eq_no_case(String s1, String s2);
b8     str_start_with(String s, String pref);
b8     str_end_with(String s, String suff);
b8     str_contain(String s, String sub);
b8     str_next_split(String* rest, char delim, String* out);
b8     str_next_line(String* rest, String *out);
b8     str_next_token(String* rest, String *out);
b8     str_to_u64(String s, u64* out);
b8     str_to_i64(String s, i64* out);
void   str_list_push(LinearArena arena, StringList* list, String s);
void   str_list_push_cp(LinearArena arena, StringList* list, String s);
StringList     str_split_char(LinearArena arena, String s, char delim);
StringList     str_split_lines(LinearArena arena, String s);
StringList     str_split_tokens(LinearArena arena, String s);
StringList     str_split_char_cp(LinearArena arena, String s, char delim);
StringList     str_split_lines_cp(LinearArena arena, String s);
StringList     str_split_tokens_cp(LinearArena arena, String s);
String         str_list_join(LinearArena arena, StringList list, String separator);
StringBuilder  sb_create(LinearArena arena, u64 initial_capacity);
b8             sb_append(StringBuilder* sb, String s);
b8             sb_append_char(StringBuilder* sb, char c);
b8             sb_append_codepoint(StringBuilder* sb, Codepoint cp);
b8             sb_append_fmt(StringBuilder* sb, const char* fmt, ...);
b8             sb_append_vfmt(StringBuilder* sb, const char* fmt, va_list args);
b8             sb_append_list(StringBuilder* sb, StringList list);
void           sb_rewind(StringBuilder* sb, u64 rewind_by);
void           sb_clear(StringBuilder* sb);
String         sb_str(const StringBuilder* sb);
void           sb_destroy(StringBuilder* sb);
b8             codepoint_is_valid(Codepoint cp);               // <= CODEPOINT_MAX and not a surrogate
b8             codepoint_is_high_surrogate(u16 unit);
b8             codepoint_is_low_surrogate(u16 unit);
Codepoint      codepoint_from_surrogates(u16 high, u16 low);   // for JSON \uD83D\uDE00 and UTF-16 input
u32            codepoint_utf8_size(Codepoint cp);              // 1 to 4, or 0 when invalid
u32            codepoint_to_utf8(Codepoint cp, char out[UTF8_MAX_BYTES]); // bytes written, 0 when invalid
u32            codepoint_to_utf16(Codepoint cp, u16 out[2]);   // units written (1 or 2), 0 when invalid
DecodedCodepoint str_decode_codepoint(String s, u64 at);          // decode at a byte offset
b8             str_next_codepoint(String* rest, Codepoint* out);  // invalid byte yields CODEPOINT_REPLACEMENT and advances 1
b8             str_is_valid_utf8(String s);
u64            str_codepoint_count(String s);
u64            str_codepoint_offset(String s, u64 codepoint_index); // byte offset of the n-th codepoint, STR_NPOS if out of range
u64            str_align_to_codepoint(String s, u64 at);          // moves `at` back to the start of its codepoint (safe cut point)
String         str_substr_codepoints(String s, u64 start, u64 count); // start and count in codepoints, result is a view
String         str_from_utf16(LinearArena arena, const u16* data, u64 len);
String         str_from_utf16_nt(LinearArena arena, const u16* null_terminated);
WideString        wstr_from_str(LinearArena arena, String s);
u16*           wstr_to_wcstr(LinearArena arena, WideString ws);   // null-terminated copy for Win32 calls
