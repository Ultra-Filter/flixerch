# `Flixerch` & `dlib` (& `cbld`)

This project contain 3 parts:

- `dlib`: This part contain utils and other stuff
    that we separate from `flixerch` because it is generic and
    we can use it in another project (mostly me [DOR]).
- `flixerch`: this one used `dlib` as core utils and link against
    as a static lib (we link and don't include just because I'm
    kind of lazy and i don't want to compile the entire core each time
    but it's not actually a good reason cause it takes this amount of
    time to link against and to link against those object files... )
- `cbld`: this is the final version of the build system and its coming
    soon (& it uses `dlib`...)

## OK? How do you use it you ask

### Creating a static library out of `dlib` requires a few steps

```bash
    cd ./dlib
```

First we compile to object files all the source files:
For example compiling `src/memory/larena.c` can be compiled like this:

```bash
    gcc -o build/debug/object_files/src_memory_larena.o \
    -c -g src/memory/larena.c -Wall -Wextra -Iinclude -std=c11 -D_DEBUG

```

You need to do this for all source files in `dlib/src`
for that i use the old `dbld.exe` which i uploaded to GitHub but
if it makes problems (and it will) you can write a simple batch/bash script
that for each source in `dlib/src` compile it as shown above.

Final step we need to make a static library out of it:

```bash
    ar rcs build/debug/libdlib.a build/debug/object_files/*.o
```

NOTE: i did upload build_lib.batch file that run this for you and also
delete the old `libdlib.a` file (don't ask..., but you need it unless you
love linker redefinition errors)

### Creating an executable of `flixerch`

First go into `flixerch`.

```bash
    cd flixerch
```

Now you need to compile all `flixerch` sources and link it with `dlib` and
all others `flixerch` dependencies.

Example command to compile `flixerch`

```bash
    gcc -D_DEBUG -Wall -Wextra -std=c11 -o flixerch.exe \
    -g src/*.c src/graphics/*.c -Isrc \
    -Ideps/include -I../dlib/include -Ldeps/libs \
    -L../dlib/build/debug -l:libdlib.a -lglfw3 \
    -lopengl32 -lgdi32
```

And finally (if everything went OK which I do assume that it won't) you can run:

```bash
    .\flixerch.exe
```

And see the totally overrated `flixerch` is action. :) Enjoy!
