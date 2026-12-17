#include <stdio.h>
#include <dlib/utils/str.h>
#include <dlib/memory/sarena.h>

int main(void) {
    sarena_init(MB(64));
    ScopeArena sa = sarena_get(NULL);


    String line1 = str_cstr("#include <stdio.h>");
    String line2 = str_cstr("int main(void) {");
    String line3 = str_cstr("    printf(\"Hello World!\\n\");\r");
    String line4 = str_cstr("    return 0;");
    String line5 = str_cstr("}");

    String prog1 = str_concat_delim(sa.arena, line1, line2, '\n');
    String prog2 = str_concat_delim(sa.arena, prog1, line3, '\n');
    String prog3 = str_concat_delim(sa.arena, prog2, line4, '\n');
    String program = str_concat_delim(sa.arena, prog3, line5, '\n');

    String token = STR_EMPTY;
    while (str_next_token(&program, &token)) {
        printf("Token: "STR_FMT"\n",STR_ARG(token));
    }

    sarena_release(&sa);
    sarena_shutdown();
    return 0;
}
