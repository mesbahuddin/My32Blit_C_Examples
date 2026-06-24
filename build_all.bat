@echo off
setlocal enabledelayedexpansion
set SDK=%CD%\..\My32Blit_C
cd /d "%~dp0"
set PASS=0
set FAIL=0
set FAILED_PROJECTS=

for %%p in (
    logo sprite-test doom-fire fizzlefade geometry matrix-test metadata-test
    palette-cycle palette-swap particle raycaster rotozoom saves scrolly-tile
    serial-debug text tilemap-test tilt timer-test tunnel tween-demo tween-test
    waveform-demo jpeg mp3 audio-test audio-wave flight platformer shmup voxel
    profiler-test
) do (
    if exist "%%p\CMakeLists.txt" (
        if not exist "%%p\build" mkdir "%%p\build"
        pushd "%%p\build"
        cmake .. -GNinja "-DCMAKE_TOOLCHAIN_FILE=!SDK!/cmake/toolchains/gcc-arm-none-eabi.cmake" -DCMAKE_BUILD_TYPE=RelWithDebInfo >nul 2>&1
        if !errorlevel! neq 0 (
            echo [CFGFAIL] %%p
            set /a FAIL+=1
            set FAILED_PROJECTS=!FAILED_PROJECTS! %%p
            popd
            goto :next
        )
        ninja >nul 2>&1
        if !errorlevel! neq 0 (
            echo [BUILDFAIL] %%p
            set /a FAIL+=1
            set FAILED_PROJECTS=!FAILED_PROJECTS! %%p
            popd
            goto :next
        )
        if exist "%%p.blit" (
            echo [PASS] %%p
            set /a PASS+=1
        ) else (
            echo [NOBLIT] %%p
            set /a FAIL+=1
            set FAILED_PROJECTS=!FAILED_PROJECTS! %%p
        )
        popd
    ) else (
        echo [SKIP] %%p (no CMakeLists.txt)
    )
    :next
)

echo.
echo ===== RESULTS =====
echo Passed: %PASS%
echo Failed: %FAIL%
if not "!FAILED_PROJECTS!"=="" echo Failed projects:!FAILED_PROJECTS!
echo ===================
