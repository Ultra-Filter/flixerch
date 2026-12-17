# 3 Projects We Have Here

- `cbld` a robust and fast build cli tool.
- `dlib` a simple performant & consistant library for C.
- `flixerch` a movie recommendation and searching app.

## Dependecy Structure

`cbld` & `flixerch` uses dlib, All of them uses the `cbld` executable to build thierselves.

## What `dlib` Offers

Supports c99 syntax & compiles on Clang & GCC with `-Wall -Wextra -Wpedantic`.

- **Memory**
    - *Linear Arena*: Simple & Fast linear arena as base for all other arenas.
    - *Scratch Arena*: 2 Lives arena per thread for scratch usage.
    - *Chunk Arena*: Free list arena supports allocating & freeing chunks.
    - *Shared Arena*: Wrapper over Linear Arena with mutexes & concurency checks.

- **Containers**
    - *Ring Queue*: Dynamic ring queue.
    - *Hash Table*: Dynamic hash table with collision resolution as seperate chaining.
    - *Dynamic Array*: Dynmaic array with bounds check.
    - *Search Tree*: A red-black tree implementation.
    - *Stack*: Stack interface layer over existing memory.
    - *Heap*: Dynamic sized min/max heap.

- **General**
    - *Thread Pool*: Simple thread pool.
    - *Job System*: Uses thread pool and delegates jobs.
    - *Logger*: File & Console logging with convenient log macros + dump on crush.
    - *Profiler*: A simple profiler zones, disappear on release.
    - *String*: A mutable string view, builder & codepoints support & UTF encode\decode.
    - *JSON Parser*: A simple & fast JSON Reader & Writer.
    - *CLI*: Command Line Interface utils for reading and writing safely.
    - *Path*: Path API with normalization and coverters to support multiple platforms.

- **Math**
    - *Linear Algebra*: Matrices & Vectors functionalities.
    - *Complex*: Complex Numbers & Quaternions.
    - *Geometry*: Shapes intersection, translation and other geometry functionalities.

- **Platform**
    - *Platform API*: OS Specifics - Files, Memory, Console, Mutexes, ... .
    - *Platform WIN32*: Implementation of the API for Windows.
    - *Platform Linux*: Implementation of the API for linux.

## What `cbld` Does

### Usage

```cmd
    cbld [--verbose | --timing] <command> <command-args> -- passed program args
```

### Example

```cmd
    cbld help target-new
    cbld --timing target-new Hello-World
    cbld target-list
    cbld target-attach main.c
    cbld target-lang C
    cbld target-compiler C:/Path/To/GCC.exe
    cbld target-build Hello-World
    cbld target-exe Hello-World
    cbld template-new Hello-World
    cbld template-list
```

### Options

Each option can come with `--verbose` and `--timing` before. The `--verbose` will print tracing and debug information while running, the `--timing` will print time stats.

The `--` flag is used to pass args to the program launched by cbld.

- `target-new <name> [--clone <name>]`: Creates new build target, optionally clone existing.
- `target-delete <name>`: delete the target.
- `target-list`: Prints all available targets.
- `target-log <name>`: logs the saved config of build target.
- `target-build <name>`: Builds the build target.
- `target-clean <name>`: clean cache of the target.
- `target-compile <name>`: Compile only no linking.
- `target-run <name>`: Builds & Runs the build target.
- `target-exe <name>`: Runs the build target.
- `target-rebuild <name>`: Clean cache & Builds the build target.
- `target-attach <name> <files|directories...>`: Attach directories or files to a build target.
- `target-detach <name> <files|directories...>`: Detach directories or files from a build target.  
- `target-compiler <name> <compiler_path>`: Set the compiler used for build target.
- `target-lang <name> <C|CPP>`: Set language for build target.
- `target-pre <name> <task.exe/task.cmd/task.sh>`: adds a task to run pre building the tagert.
- `target-post <name> <task.exe/task.cmd/task.sh>`: adds a task to run post building the tagert.
- `target-rename <old> <new>`: Renames a terget from old to new name.
- `target-pch <name> <true|false>`: Whether to use Pre-Compiled-Headers for target.
- `target-watch <name> <true|false>`: Whether to watch targetr files and build on save.
- `compile-flag <name> <flags...>`: Adds compiler flags to target compilation stage.
- `compile-flag-list <name>`: Prints the ved compile flags.
- `compile-flag-delete <name> <flag>`: Removes the flag from compile flags.
- `compile-include <name> <directories...>`: Include directories in compilation stage.
- `compile-include-delete <name> <directory>`: Removes an included directory.
- `link-flag <name> <flags...>`: Adds linker flags to target linking stage.
- `link-flag-delete <name> <flag>`: Remove a saved flag from linking stage.
- `link-flag-list <name>`: Print the saved link flags.
- `link-include <name> <directories...>`: Include directories in linking stage.
- `link-include-delete <name> <directory>`: Remove a saved directory from linking stage.
- `link-include-list <name>`: Prints the saved link include dirs.
- `link-lib <name> <libs names...>`: adding libs to link against.
- `link-lib-list <name>`: Prints the saved linked libraries.
- `link-lib-delete <name> <lib>`: Removes saved linked library.
- `link-lib-reorder <name> <lib> <index>`: Reorder the libs, move lib to index.
- `compile-cmds <name>` creates compile_commands.json based on config.
- `tamplate-new <target-name> <template-name>`: Saves the target files & config to template.
- `tamplate-delete <template-name>`: Deletes a saved template.
- `template-list`: Prints all available templates.
- `template-rename <old> <new>`: Renames a template from old to new name.
- `template-use <name>`: Copies the entire template to current dir.
- `vscode-tasks <name>`: Create .vscode/tasks.json with tasks based on config saved.
- `vscode-launch <name>`: Create .vscode/launch.json with launch based on config saved.
- `vscode-ccpp_prop <name>`: Create .vscode/c_cpp_properties.json based on config saved.
- `clangd <name>`: Create .clangd based on config saved.
- `gitignore`: Create .gitignore ignoring all cache but keeps config.
- `help [cmd]`: Prints options or verbose information about command if provided. 
- `interact`: Swicthing to a TUI frontend for editing configs for targets and templates.

## What Flixerch Trying To Create

### Libraries & Why Use Them

*Note* Consider using `SDL (windowing & input & audio & image)`
    instead of `GLFW & OpenAL & stb_image`.

- `dlib` Core, Math, Platform, ...
- `GLFW` Windowing & Input.
- `GLAD` OpenGL functions loader.
- `libcurl` Web sockets & stream.
- `stb_image` Image decoding.
- `FFmpeg` Video decoding.
- `OpenAL` Audio decoding.
- `Freetype2` Font loading & Rasterizing.
- `HarfBuzz` Word shaping & text layout calculator.
- `unibreak` Line breaking.
- `FreeBidi` Bidirectional text reordering.
- `SQLite` Local database & cache.
- `TMDB` for movie data.


### Graphics

- **Window**: abstract layer over `GLFW` with
    window events queue and input handling.
- **GPU Buffer**: a GPU buffer object
    abstracts the population and usage of an OpenGL buffer.
- **Vertex Array**: a vertex array object
    abstract the usage of an OpenGL vertex array.
- **Quad Renderer**: handles the
    instancing of quads and quad-data uploads to GPU.
- **Renderer**: the main renderer API
    goes here, manages the different renderers and own the frame arena.
- **Color**: declare color types and
    colors constant and functionalities to transform color spaces.
- **Atlas Generator**: handles atlas
    packing using skyline algorithm. (support online & offline with different optimizations).

### Text

- **Font Loader**: handles font loading, caching,
    matching (glyph -> font).
- **Text Shaping**: handles the text
    shaping (HarfBuzz wrapper).
- **Line Breaking**: handles breaking
    sentences by container width.
- **Rasterizer**: handles rasterizing
    of glyphs.
- **Cacher**: handles caching calculations
    and rasterizations.
- **Text Calculator**: external API
    with text size calculator abstracts loading, shaping, breaking & rasterizing.

### Image

- **Loader**: handles loading & decoding images.
- **Cacher**: handles image caching.

### Audio

- **Loader**: handles loading & decoding audios.
    & matching (audio object -> parser).
- **Player**: handles playing audio.
- **Cacher**: handles audio caching.

### Video

- **Loader**: handles loading & decoding videos.
- **Player**: plays a video stream combines
    audio and image sequence.
- **Syncronizer**: handles syncronization between frame image and audio sample.
- **Cacher**: handles video caching.

### UI

- **UI System**: external API for UI creation.
- **UI Layout Calculator**: immediate
    API with retain Back-End.
- **UI Style Sheet**: declares global styles
    for reusable UI elements & consistency (CSS var style).
- **UI Pages**: declares constant pages (HTML - style).
- **UI Widgets**: declares reusable widgets
    with related functionalities (NO Styling).

### Web

- **Web System**: external API used for executing
    http requests and responds.
- **URL_resolver**: handles resolving URLs to direct streams.

### Database

- **DB**: external API used by outside of this module.
- **SQL Reader**: handles reading from local database.
- **SQL Writer**: handles writing to local database.

### Recommendation System

- **Personalizer**: Keeps track of user selection and keeps suggestion personalized.
- **Content Embbedder**: Vectorize content and keywords & similarties algorithms.
- **Semantic Searcher**: Handles semantic search to keywords mappings.

### App

- **User**: Handles user saved data, uses other modules to personlize the app.
- **Data Components**: Movie, Series, and other app components.
- **Main**: Main thread init all modules and threads, Infinite loop.
