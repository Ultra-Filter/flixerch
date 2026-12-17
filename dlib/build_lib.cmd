@echo off
setlocal EnableDelayedExpansion

set "files="

pushd C:\dev\pdp\dlib\build\debug\object_files

for /r %%f in (*.o) do (
    set "str=%%f"
    echo !str!| find "main" >nul
    if !errorlevel! equ 0 (
        echo skipping: %%f
    ) else (
        set "files=!files! "%%f""
    )
)

popd

rm build/debug/libdlib.a

ar rcs build/debug/libdlib.a %files%

endlocal
